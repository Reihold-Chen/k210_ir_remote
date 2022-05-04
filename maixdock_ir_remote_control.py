import time
from machine import Timer
import socket
import network
import gc
import os
import machine
from fpioa_manager import fm
from board import board_info

#需要修改的地方
wifiName = "ReiholdAP"                   #wifi 名称，不支持5G wifi
wifiPassword = "13172740961."       #wifi 密码
clientID = "cbf10a41475b46db9053a026db09b3f5"            # Client ID ，密钥，巴法云控制台获取
myTopic='k210irremote'                     # 需要订阅的主题值，巴法MQTT控制台创建

#默认设置
serverIP = 'bemfa.com'    # mqtt 服务器地址
port = 8344

# WIFI 连接函数   maixpy 适配完成
def do_connect():
    fm.register(7,fm.fpioa.UART2_TX) # wifi的引脚，详见
                                     # https://github.com/sipeed/MaixPy_scripts
                                     # /blob/master/board/config_maix_dock.py 配置文件
    fm.register(6,fm.fpioa.UART2_RX)
    uart = machine.UART(machine.UART.UART2,115200,timeout=1000, read_buf_len=4096)
    nic=network.ESP8285(uart)
    nic.connect(wifiName,wifiPassword)
    if not nic.isconnected():
        print('connecting to network...')
        nic.connect(wifiName, wifiPassword)
        while not nic.isconnected():
            pass
    print('connect  WiFi ok')



# tcp 客户端初始化 #TODO
def connect_and_subscribe():
  addr_info = socket.getaddrinfo(serverIP, port)
  addr = addr_info[0][-1]
  client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)   # 创建TCP的套接字,也可以不给定参数。默认为TCP通讯方式
  client.connect(addr)                                 # 设置要连接的服务器端的IP和端口,并连接
  substr = 'cmd=1&uid='+clientID+'&topic='+myTopic+'\r\n'
  client.send(substr.encode("utf-8"))
  print("Connected to %s" % serverIP)
  return client

#心跳 #TODO
def Ping(self):
    # 发送心跳
    try:
        keeplive = 'ping\r\n'
        client.send(keeplive.encode("utf-8"))
    except:
        restart_and_reconnect()

# 重新连接  #TODO
def restart_and_reconnect():
  print('Failed to connect to TCP  broker. Reconnecting...')
  time.sleep(10)
  machine.reset()



#============= 主函数 ============== #TODO
 #开始连接WIFI
do_connect()

#开始连接TCP
try:
  client = connect_and_subscribe()
except OSError as e:
  restart_and_reconnect()

 #开启定时器，定时发送心跳
tim = Timer(Timer.TIMER0, Timer.CHANNEL0, mode=Timer.MODE_PERIODIC, period=3000, callback=Ping )

while True:
  try:
    data = client.recv(256)                         # 从服务器端套接字中读取1024字节数据
    if(len(data) != 0):                                 # 如果接收数据为0字节时,关闭套接字
        data=data.decode('utf-8')
        print(data.strip())                              # 去掉尾部回车换行符，并打印接收到的字符
  except OSError as e:                            # 如果出错就重新启动
    print('Failed to connect to  broker. Reconnecting...')
    restart_and_reconnect()

