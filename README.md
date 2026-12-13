# Qt Realtime Monitor（多线程实时监控上位机）

基于 **C++17 / Qt 5 / QCustomPlot** 开发的多线程设备实时监控上位机，配合 Python 模拟下位机（TCP Server）实现传感器数据实时采集、双通道波形绘制、动态阈值超温告警与历史数据 CSV 导出。

## 架构设计

```text
[device_sim.py (TCP :8888)]
       │  10Hz 推流: DATA,<t>,<temp>,<humi>\n
       │  控制指令:  CMD:PAUSE / CMD:RESUME\n
       ▼
[qt_realtime_monitor]
  ├─ 后台工作线程 NetWorker (QThread::moveToThread)
  │    └─ QTcpSocket 异步收发 + 基于 '\n' 的防粘包/半包拆包
  └─ 主线程 Widget (UI)
       ├─ QCustomPlot 实时双曲线（温度 + 湿度，支持拖拽缩放）
       ├─ QImage + QPainter 动态扫描画面与可调阈值超温告警
       ├─ 实时日志输出窗口
       └─ std::vector 历史缓存 + QFileDialog / QTextStream 导出 CSV
```

## 核心特性
- **UI 与通信解耦**：采用 `QThread::moveToThread` 将网络通信与拆包逻辑放入独立后台线程，跨线程通过信号槽通信，避免界面卡顿；析构时 `quit() + wait()` 优雅回收线程。
- **TCP 防粘包处理**：使用 `QByteArray` 接收缓冲区按 `\n` 逐帧切割协议，正确处理粘包与半包。
- **双通道实时曲线**：基于 `QCustomPlot` 实时绘制温度、湿度双曲线，10 秒滑动时间窗口自动滚动。
- **动态阈值告警**：支持运行期通过 `QDoubleSpinBox` 实时调整告警阈值，超温时监控画面切换红底并叠加居中告警提示。
- **数据落盘**：缓存历史采样记录并支持一键导出标准 `.csv` 文件。

## 运行效果

![Demo](docs/demo.png)

## 编译与运行（Ubuntu 24.04 + Qt 5.14.2）

1. **启动模拟下位机**：
   ```bash
   python3 device_sim.py
   ```
2. **编译并运行 Qt 上位机**：
   - 使用 Qt Creator 打开 `qt_realtime_monitor.pro` 构建运行；
   - 或命令行构建：
     ```bash
     mkdir -p build && cd build
     qmake ../qt_realtime_monitor.pro
     make -j4
     ./qt_realtime_monitor
     ```
3. 点击 **Connect** 连接 `127.0.0.1:8888`，测试 **Pause/Resume**、调整阈值触发告警、点击 **Export** 导出 CSV。
