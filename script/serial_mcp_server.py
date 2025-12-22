'''
Author: 胡明豪 huminghao@henu.edu.cn
Date: 2025-12-22 16:24:48
LastEditors: 胡明豪 huminghao@henu.edu.cn
LastEditTime: 2025-12-22 16:25:56
FilePath: \Smart_energy_terminals_v2\script\serial_mcp_server.py
Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
'''
import asyncio
import serial
import serial.tools.list_ports
from mcp.server.fastmcp import FastMCP

# 初始化 MCP Server
mcp = FastMCP("SerialMonitor")

# 配置串口参数 (请根据你的实际情况修改 COM 口和波特率)
DEFAULT_PORT = "COM8"  # 你的开发板端口，如果不确定可以看设备管理器
BAUD_RATE = 115200

def get_available_ports():
    return [p.device for p in serial.tools.list_ports.comports()]

@mcp.tool()
def list_ports() -> str:
    """列出当前电脑上所有可用的串口"""
    ports = get_available_ports()
    return f"可用端口: {', '.join(ports)}" if ports else "未发现可用串口"

@mcp.tool()
def read_serial(lines: int = 20, port: str = DEFAULT_PORT) -> str:
    """
    自开发板读取最近的串口日志。
    :param lines: 读取的行数
    :param port: 串口号 (如 COM3)
    """
    try:
        with serial.Serial(port, BAUD_RATE, timeout=0.5) as ser:
            # 尝试清除缓冲区获取最新数据
            ser.reset_input_buffer()
            output = []
            for _ in range(lines):
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    output.append(line)
            return "\n".join(output) if output else "串口当前无输出数据。"
    except Exception as e:
        return f"无法读取串口 {port}: {str(e)}"

if __name__ == "__main__":
    mcp.run()
