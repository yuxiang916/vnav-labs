from pathlib import Path
import subprocess,os,time,signal
os.environ.update(ROS_MASTER_URI='http://127.0.0.1:11315',ROS_IP='127.0.0.1',ROS_HOSTNAME='localhost')
root=Path.home()/'newlabs';out=root/'results/lab5/ros_check';out.mkdir(parents=True,exist_ok=True)
processes=[]
def start(name,args):
    log=(out/(name+'.log')).open('w')
    p=subprocess.Popen(args,stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
    processes.append((name,p,log));return p
try:
    start('master',['roscore','-p','11315']);time.sleep(3)
    start('SIFT',['rosrun','lab_5','track_features','__name:=sift_demo','_mode:=1','_descriptor:=SIFT','_image_topic:=/demo/rgb'])
    start('LK',['rosrun','lab_5','track_features','__name:=lk_demo','_mode:=1','_descriptor:=LK','_image_topic:=/demo/rgb'])
    import rospy,cv2
    from sensor_msgs.msg import Image
    rospy.init_node('recorded_frame_replay',disable_signals=True)
    pub=rospy.Publisher('/demo/rgb',Image,queue_size=10)
    for _ in range(100):
        if pub.get_num_connections()>=2:break
        time.sleep(.1)
    assert pub.get_num_connections()==2,'Both trackers must subscribe'
    for index in range(10):
        image=cv2.imread(str(root/f'data/lab5_30fps/{index:06d}.png'),cv2.IMREAD_GRAYSCALE)
        message=Image();message.header.stamp=rospy.Time.now();message.height,message.width=image.shape
        message.encoding='mono8';message.step=message.width;message.data=image.tobytes()
        pub.publish(message);time.sleep(.35)
    time.sleep(2)
    for name,p,log in processes[1:]:os.killpg(p.pid,signal.SIGINT);p.wait(timeout=8);log.close()
    for name in ['SIFT','LK']:
        text=(out/(name+'.log')).read_text();assert 'samples=9' in text,(name,text)
    (out/'validation.txt').write_text('Recorded dataset frames: 10\nSIFT pairs: 9\nHarris-LK pairs: 9\nROS_TOPIC_CHECK_PASS\n')
    print('ROS_TOPIC_CHECK_PASS: both trackers processed 9 real-image pairs')
finally:
    for name,p,log in reversed(processes):
        if p.poll() is None:
            os.killpg(p.pid,signal.SIGINT)
            try:p.wait(timeout=6)
            except subprocess.TimeoutExpired:os.killpg(p.pid,signal.SIGTERM)
        if not log.closed:log.close()
