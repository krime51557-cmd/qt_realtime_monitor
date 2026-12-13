import socket, time, math, threading

HOST, PORT = "0.0.0.0", 8888
paused = False

def handle_client(conn, addr):
    global paused
    print(f"[DeviceSim] 上位机已连接: {addr}")
    conn.setblocking(False)
    t = 0.0
    try:
        while True:
            # 1. 非阻塞检查上位机反向指令
            try:
                cmd = conn.recv(1024).decode("utf-8", errors="ignore").strip()
                if cmd == "":
                    break
                if "CMD:PAUSE" in cmd:
                    paused = True
                    print("[DeviceSim] 收到指令: 暂停采样")
                elif "CMD:RESUME" in cmd:
                    paused = False
                    print("[DeviceSim] 收到指令: 恢复采样")
            except BlockingIOError:
                pass

            # 2. 发送模拟温湿度数据（按 '\n' 分帧）
            if not paused:
                temp = 25.0 + 5.0 * math.sin(t * 1.2)
                humi = 55.0 + 10.0 * math.cos(t * 0.8)
                msg = f"DATA,{t:.2f},{temp:.2f},{humi:.2f}\n"
                conn.sendall(msg.encode("utf-8"))
                t += 0.1
            time.sleep(0.1)
    except (ConnectionResetError, BrokenPipeError):
        pass
    finally:
        conn.close()
        print(f"[DeviceSim] 上位机已断开: {addr}")

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind((HOST, PORT))
server.listen(1)
print(f"[DeviceSim] 模拟下位机已启动，监听 {HOST}:{PORT} ...")
while True:
    conn, addr = server.accept()
    threading.Thread(target=handle_client, args=(conn, addr), daemon=True).start()
