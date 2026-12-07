from pathlib import Path
import subprocess,os,time,signal,csv,struct
import numpy as np
os.environ.update(ROS_MASTER_URI='http://127.0.0.1:11316',ROS_IP='127.0.0.1',ROS_HOSTNAME='localhost')
root=Path.home()/'newlabs';out=root/'results/lab6/ros_check';out.mkdir(parents=True,exist_ok=True)
processes=[]
def start(name,args):
    log=(out/(name+'.log')).open('w')
    p=subprocess.Popen(args,stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
    processes.append((name,p,log));return p
try:
    start('master',['roscore','-p','11316']);time.sleep(3)
    import rospy,cv2
    from sensor_msgs.msg import Image,CameraInfo
    from nav_msgs.msg import Odometry
    rospy.init_node('lab6_recorded_rgbd_replay',disable_signals=True)
    rgb=rospy.Publisher('/rgb_images_topic',Image,queue_size=30)
    dep=rospy.Publisher('/depth_images_topic',Image,queue_size=30)
    odom=rospy.Publisher('/ground_truth_pose',Odometry,queue_size=30)
    info=rospy.Publisher('/camera_info',CameraInfo,queue_size=1,latch=True)
    calibration=CameraInfo();calibration.width=720;calibration.height=480
    calibration.K=[415.69219381653056,0,360,0,415.69219381653056,240,0,0,1];calibration.D=[0,0,0,0]
    info.publish(calibration)
    frames=(root/'office_frames/frames.txt').read_text().splitlines()
    body=np.loadtxt(root/'office_frames/body_poses.csv',delimiter=',',skiprows=1)
    summaries=[]
    for method in range(4):
        filename=out/f'method{method}.csv'
        p=start(f'method{method}',['rosrun','lab_6','pose_estimation',f'__name:=pose_demo_{method}',f'_pose_estimator:={method}',f'_output_csv:={filename}'])
        for _ in range(100):
            if min(rgb.get_num_connections(),dep.get_num_connections(),odom.get_num_connections())>=1:break
            time.sleep(.1)
        assert min(rgb.get_num_connections(),dep.get_num_connections(),odom.get_num_connections())>=1
        time.sleep(.5)
        for index in range(400,420):
            row=frames[index].split();t=rospy.Time.from_sec(body[index,0]*1e-9)
            image=cv2.imread(row[1],cv2.IMREAD_GRAYSCALE)
            raw=Path(row[2]).read_bytes();width,height=struct.unpack('<II',raw[:8])
            a=Image();a.header.stamp=t;a.height,a.width=image.shape;a.encoding='mono8';a.step=a.width;a.data=image.tobytes()
            b=Image();b.header.stamp=t;b.width=width;b.height=height;b.encoding='32FC1';b.step=width*4;b.data=raw[8:]
            c=Odometry();c.header.stamp=t;c.header.frame_id='world';c.child_frame_id='base_link_gt'
            c.pose.pose.position.x,c.pose.pose.position.y,c.pose.pose.position.z=body[index,1:4]
            c.pose.pose.orientation.x,c.pose.pose.orientation.y,c.pose.pose.orientation.z,c.pose.pose.orientation.w=body[index,4:8]
            odom.publish(c);dep.publish(b);rgb.publish(a);time.sleep(.55)
        time.sleep(3)
        os.killpg(p.pid,signal.SIGINT);p.wait(timeout=8)
        rows=list(csv.DictReader(filename.open()));success=sum(int(row['success']) for row in rows)
        assert len(rows)==19,(method,len(rows))
        assert success>=15,(method,success)
        summaries.append(f'method={method} synchronized_pairs={len(rows)} successful_poses={success}')
        time.sleep(1)
    (out/'validation.txt').write_text('\n'.join(summaries)+'\nROS_RGBD_TOPIC_CHECK_PASS\n')
    print('\n'.join(summaries));print('ROS_RGBD_TOPIC_CHECK_PASS')
finally:
    for name,p,log in reversed(processes):
        if p.poll() is None:
            os.killpg(p.pid,signal.SIGINT)
            try:p.wait(timeout=6)
            except subprocess.TimeoutExpired:os.killpg(p.pid,signal.SIGTERM)
        if not log.closed:log.close()
