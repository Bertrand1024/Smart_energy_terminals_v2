#ifndef __W25Q128_H
#define __W25Q128_H

#include "spi/spi.h"

/* W25Q128 Settings */
#define W25Q128_PAGE_SIZE       256
#define W25Q128_SECTOR_SIZE     4096
#define W25Q128_BLOCK_SIZE      65536
#define W25Q128_TOTAL_SIZE      (16*1024*1024)

/* CS Pin Definition */
#ifndef W25Q_CS_Pin
#define W25Q_CS_Pin GPIO_PIN_14
#define W25Q_CS_GPIO_Port GPIOB
#endif

#define W25Q_CS_LOW()   HAL_GPIO_WritePin(W25Q_CS_GPIO_Port, W25Q_CS_Pin, GPIO_PIN_RESET)
#define W25Q_CS_HIGH()  HAL_GPIO_WritePin(W25Q_CS_GPIO_Port, W25Q_CS_Pin, GPIO_PIN_SET)

/* Commands */
#define W25X_WriteEnable        0x06
#define W25X_WriteDisable       0x04
#define W25X_ReadStatusReg1     0x05
#define W25X_ReadStatusReg2     0x35
#define W25X_WriteStatusReg     0x01
#define W25X_ReadData           0x03
#define W25X_FastReadData       0x0B
#define W25X_PageProgram        0x02
#define W25X_SectorErase        0x20
#define W25X_BlockErase32       0x52
#define W25X_BlockErase64       0xD8
#define W25X_ChipErase          0xC7
#define W25X_PowerDown          0xB9
#define W25X_ReleasePowerDown   0xAB
#define W25X_ManufactDeviceID   0x90
#define W25X_JedecDeviceID      0x9F

/* API */
uint8_t  W25Q128_Init(void);
uint16_t W25Q128_ReadID(void);
void     W25Q128_Read(uint8_t *pBuffer, uint32_t addr, uint32_t size);
void     W25Q128_Write(uint8_t *pBuffer, uint32_t addr, uint32_t size);
void     W25Q128_WriteNoCheck(uint8_t *pBuffer, uint32_t addr, uint32_t size);
void     W25Q128_EraseSector(uint32_t sectorNum);
void     W25Q128_EraseChip(void);

#endif
