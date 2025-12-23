/**
 ****************************************************************************************************
 * @file        touch.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.1
 * @date        2023-05-29
 * @brief       触摸屏 驱动代码
 *   @note      支持电阻/电容式触摸屏
 *              触摸屏驱动（支持ADS7843/7846/UH7843/7846/XPT2046/TSC2046/GT9147/GT9271/FT5206/GT1151等）代码
 *
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 探索者 F407开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 * 修改说明
 * V1.0 20211025
 * 第一次发布
 * V1.1 20230529
 * 1，新增对ST7796 3.5寸屏 GT1151的支持
 * 2，新增对ILI9806 4.3寸屏 GT1151的支持
 ****************************************************************************************************
 */

#include "stdio.h"
#include "stdlib.h"
#include "lcd/lcd.h"
#include "touch/touch.h"
//#include "24cxx/24cxx.h"
#include "delay/delay.h"

static uint8_t tp_scan(uint8_t mode);
void tp_adjust(void);
uint8_t tp_init(void);



_m_tp_dev tp_dev =
{
    tp_init,
    tp_scan,
    tp_adjust,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};

/**
 * @brief       SPI写数据
 *   @note      向触摸屏IC写入1 byte数据
 * @param       data: 要写入的数据
 * @retval      无
 */
/* Resistive touch functions removed */

static uint8_t tp_scan(uint8_t mode)
{
    // Not supported
    return 0;
}

void tp_adjust(void)
{
    // Not supported
}

/**
 * @brief       触摸屏初始化
 * @param       无
 * @retval      0,没有进行校准
 *              1,进行过校准
 */
uint8_t tp_init(void)
{
    tp_dev.touchtype = 0;                   /* 默认设置(电阻屏 & 竖屏) */
    tp_dev.touchtype |= lcddev.dir & 0X01;  /* 根据LCD判定是横屏还是竖屏 */

    /* 尝试初始化 GT9XXX */
    if (gt9xxx_init() == 0)
    {
        tp_dev.scan = gt9xxx_scan;
        tp_dev.touchtype |= 0X80;   /* 电容屏 */
        return 0;
    }
    
    /* 其他不支持的屏幕或电阻屏逻辑已移除 */
    /*
    if (lcddev.id == 0X1963 ...) { ... ft5206 ... }
    else { ... Resistive Screen (requires 24cxx) ...at24cxx_init(); ... }
    */

    return 1; /* 初始化失败 */
}









