#include "w25q128/w25q128.h"
#include <string.h>

static uint8_t W25Q128_Buffer[4096];

static uint8_t SPI_ReadWriteByte(uint8_t txData)
{
    return spi1_read_write_byte(txData);
}

static void W25Q128_WriteEnable(void)
{
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_WriteEnable);
    W25Q_CS_HIGH();
}

static uint8_t W25Q128_ReadSR1(void)
{
    uint8_t sr;
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_ReadStatusReg1);
    sr = SPI_ReadWriteByte(0xFF);
    W25Q_CS_HIGH();
    return sr;
}

static void W25Q128_WaitBusy(void)
{
    uint32_t timeout = 200000;
    while ((W25Q128_ReadSR1() & 0x01) == 0x01) {
        if (--timeout == 0) break;
    }
}

uint16_t W25Q128_ReadID(void)
{
    uint16_t id = 0;
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_ManufactDeviceID);
    SPI_ReadWriteByte(0x00);
    SPI_ReadWriteByte(0x00);
    SPI_ReadWriteByte(0x00);
    id = SPI_ReadWriteByte(0xFF) << 8;
    id |= SPI_ReadWriteByte(0xFF);
    W25Q_CS_HIGH();
    return id;
}

uint8_t W25Q128_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* CS GPIO Init */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_14; /* Using defined W25Q_CS_Pin in main.h ideally, hardcoded here for safety */
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    
    W25Q_CS_HIGH();
    HAL_Delay(10);
    
    uint16_t id = W25Q128_ReadID();
    if (id == 0xEF17 || id == 0xEF18) {
        return 0;
    }
    return 1;
}

void W25Q128_Read(uint8_t *pBuffer, uint32_t addr, uint32_t size)
{
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_ReadData);
    SPI_ReadWriteByte((addr >> 16) & 0xFF);
    SPI_ReadWriteByte((addr >> 8) & 0xFF);
    SPI_ReadWriteByte(addr & 0xFF);
    
    for (uint32_t i = 0; i < size; i++) {
        pBuffer[i] = SPI_ReadWriteByte(0xFF);
    }
    
    W25Q_CS_HIGH();
}

static void W25Q128_PageProgram(uint8_t *pBuffer, uint32_t addr, uint16_t size)
{
    W25Q128_WriteEnable();
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_PageProgram);
    SPI_ReadWriteByte((addr >> 16) & 0xFF);
    SPI_ReadWriteByte((addr >> 8) & 0xFF);
    SPI_ReadWriteByte(addr & 0xFF);
    
    for (uint16_t i = 0; i < size; i++) {
        SPI_ReadWriteByte(pBuffer[i]);
    }
    W25Q_CS_HIGH();
    W25Q128_WaitBusy();
}

void W25Q128_WriteNoCheck(uint8_t *pBuffer, uint32_t addr, uint32_t size)
{
    uint16_t pageRemain = 256 - (addr % 256);
    if (size <= pageRemain) pageRemain = size;
    
    while (1) {
        W25Q128_PageProgram(pBuffer, addr, pageRemain);
        if (size == pageRemain) break;
        pBuffer += pageRemain;
        addr += pageRemain;
        size -= pageRemain;
        pageRemain = (size > 256) ? 256 : size;
    }
}

void W25Q128_EraseSector(uint32_t sectorNum)
{
    uint32_t addr = sectorNum * 4096;
    W25Q128_WriteEnable();
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_SectorErase);
    SPI_ReadWriteByte((addr >> 16) & 0xFF);
    SPI_ReadWriteByte((addr >> 8) & 0xFF);
    SPI_ReadWriteByte(addr & 0xFF);
    W25Q_CS_HIGH();
    W25Q128_WaitBusy();
}

void W25Q128_Write(uint8_t *pBuffer, uint32_t addr, uint32_t size)
{
    uint32_t secNum;
    uint32_t secOff;
    uint32_t writeSize;
    
    while (size > 0) {
        secNum = addr / 4096;
        secOff = addr % 4096;
        
        if (secOff == 0 && size >= 4096) {
            W25Q128_EraseSector(secNum);
            writeSize = 4096;
        } else {
            W25Q128_Read(W25Q128_Buffer, secNum * 4096, 4096);
            W25Q128_EraseSector(secNum); // Erase
            writeSize = 4096 - secOff;
            if (writeSize > size) writeSize = size;
            memcpy(&W25Q128_Buffer[secOff], pBuffer, writeSize);
            W25Q128_WriteNoCheck(W25Q128_Buffer, secNum * 4096, 4096); // Write Back full sector
            
            pBuffer += writeSize;
            addr += writeSize;
            size -= writeSize;
            continue;
        }
        
        W25Q128_WriteNoCheck(pBuffer, addr, writeSize);
        pBuffer += writeSize;
        addr += writeSize;
        size -= writeSize;
    }
}

void W25Q128_EraseChip(void)
{
    W25Q128_WriteEnable();
    W25Q_CS_LOW();
    SPI_ReadWriteByte(W25X_ChipErase);
    W25Q_CS_HIGH();
    W25Q128_WaitBusy();
}
