/*
 * m95p32_eeprom.h
 *
 *  Created on: 09-Nov-2023
 *      Author: Admin
 */

#ifndef DRIVERS_M95P32_EEPROM_M95P32_EEPROM_H_
#define DRIVERS_M95P32_EEPROM_M95P32_EEPROM_H_

#include <stdint.h>

/*****EEPROM memory block section start*****/
#define M95P32_EEPROM_TOTAL_SPACE		4194304		/*In bytes, 32 Mbits*/
#define M95P32_EEPROM_TOTAL_BLOCKS		64			/*in numbers*/
#define M95P32_EEPROM_BLOCK_SIZE		65536		/*In bytes, 64 Kbytes*/
#define M95P32_EEPROM_TOTAL_SECTORS		1024		/*in numbers*/
#define M95P32_EEPROM_SECTOR_SIZE		4096		/*In bytes, 4 Kbytes*/
#define M95P32_EEPROM_TOTAL_PAGES		8192		/*In numbers*/
#define M95P32_EEPROM_PAGE_SIZE			512			/*In bytes*/

#define M95P32_EEPROM_SUB_PAGE_SIZE		128			/*Software defined, In bytes*/
#define M95P32_EEPROM_CONFIG_SIZE		2048		/*In Bytes*/
#define M95P32_EEPROM_CONFIG_UPDATE_INTERVAL	(M95P32_EEPROM_BLOCK_SIZE / M95P32_EEPROM_PAGE_SIZE) /*In Count*/
#define M95P32_EEPROM_CONFIG_START		(M95P32_EEPROM_TOTAL_SPACE - M95P32_EEPROM_CONFIG_SIZE)		/*In bytes*/
#define M95P32_EEPROM_DATA_END_SECTION	M95P32_EEPROM_CONFIG_START	/*In Bytes*/
#define M95P32_EEPROM_TRAVERSE_SUB_PAGE_COUNT 	128
#define M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE 	45		/*In bytes*/

#define M95P32_EEPROM_START_ADDRESS		0x00
#define M95P32_EEPROM_END_ADDRESS		0x3FFFFF
/*****EEPROM memory block section end*****/

/*****EEPROM command section start*****/
#define M95P32_EEPROM_CMD_WREN			0x06		/*Write enable*/
#define M95P32_EEPROM_CMD_WRDI			0x04		/*Write disable*/
#define M95P32_EEPROM_CMD_RDSR			0x05		/*Read status register*/
#define M95P32_EEPROM_CMD_WRSR			0x01		/*Write status register*/
#define M95P32_EEPROM_CMD_READ			0x03		/*Read data single output*/
#define M95P32_EEPROM_CMD_FREAD			0x0B		/*Fast read single output with one dummy byte*/
#define M95P32_EEPROM_CMD_FDREAD		0x3B		/*Fast read dual output with one dummy byte*/
#define M95P32_EEPROM_CMD_FQREAD		0x6B		/*Fast read quard output with one dummy byte*/
#define M95P32_EEPROM_CMD_PGWR			0x02		/*Page write (erase and program)*/
#define M95P32_EEPROM_CMD_PGPR			0x0A		/*page program*/
#define M95P32_EEPROM_CMD_PGER			0xDB		/*page erase (512 bytes)*/
#define M95P32_EEPROM_CMD_SCER			0x20		/*Sector erase (4 Kbytes)*/
#define M95P32_EEPROM_CMD_BKER			0xD8		/*Block erase (64 Kbytes)*/
#define M95P32_EEPROM_CMD_CHER			0xC7		/*Chip erase*/
#define M95P32_EEPROM_CMD_RDID			0x83		/*Read identification (EE)*/
#define M95P32_EEPROM_CMD_FRDID			0x8B		/*fast read identification (EE)*/
#define M95P32_EEPROM_CMD_WRID			0x82		/*write identification (EE)*/
#define M95P32_EEPROM_CMD_DPD			0xB9		/*Deep power-down enter*/
#define M95P32_EEPROM_CMD_RDPD			0xAB		/*Deep power-down release*/
#define M95P32_EEPROM_CMD_JEDID			0x9F		/*JEDEC identification (SF)*/
#define M95P32_EEPROM_CMD_RDCR			0x15		/*Read configuration and safety register*/
#define M95P32_EEPROM_CMD_RDVR			0x85		/*Read volatile register*/
#define M95P32_EEPROM_CMD_WRVR			0x81		/*Write volatile register*/
#define M95P32_EEPROM_CMD_CLRSF			0x50		/*Clear safety sticky flags*/
#define M95P32_EEPROM_CMD_RDSFDP		0x5A		/*Read SFDP*/
#define M95P32_EEPROM_CMD_RSTEN			0x66		/*Enable reset*/
#define M95P32_EEPROM_CMD_RESET			0x99		/*Software reset*/
/*****EEPROM command section end*****/

//#define EEPROM_CS_GPIO_Port 			SPI2_CS_GPIO_Port
//#define EEPROM_CS_Pin 					SPI2_CS_Pin

typedef struct
{
	uint8_t status_SRWD : 1;				/*Status register write disable*/
	uint8_t status_TB : 1;					/*Top / bottom protect*/
	uint8_t status_BP : 3;					/*Block protection (BP2, BP1, BP0)*/
	uint8_t status_WEL : 1;					/*Write enable latch*/
	uint8_t status_WIP : 1;					/*Write in progress*/

	uint8_t configuration_DRV : 2;			/*output drive strength (DRV1, DRV0)*/
	uint8_t configuration_LID : 1;			/*identification page locked*/

	uint8_t safety_PAMAF : 1;				/*Protected array modify attempt flag*/
	uint8_t safety_PUF : 1;					/*Power-up flag*/
	uint8_t safety_ERF : 1;					/*Erase flag*/
	uint8_t safety_PRF : 1;					/*Program flag*/
	uint8_t status_ECC1C : 1;				/*ECC1 correction flag*/
	uint8_t status_ECC2C : 1;				/**/
	uint8_t status_ECC3D : 1;				/*ECC 3 detection flag*/
	uint8_t status_ECC3DS : 1;

	uint8_t volatileRegister_BUFEN : 1;		/*Buffer loading activation*/
	uint8_t volatileRegister_BUFLD : 1;		/*Buffer loading status*/
}Struct_M95P32_EEPROM_Status;

uint16_t M95P32_EEPROM_ReadStatus(Struct_M95P32_EEPROM_Status *M95P32_EEPROM_Status);
uint16_t M95P32_EEPROM_WriteOnlyCommand(uint8_t command);
uint16_t M95P32_EEPROM_WriteCommandWithData(uint8_t command, uint8_t *buffer, uint16_t size);
uint16_t M95P32_EEPROM_ReadCommandWithData(uint8_t *txBuffer, uint16_t txSize, uint8_t *rxBuffer, uint16_t rxSize);
uint16_t M95P32_EEPROM_PageErase(uint32_t address);
uint16_t M95P32_EEPROM_ChipErase();
uint16_t M95P32_EEPROM_PinInitialization();

#endif /* DRIVERS_M95P32_EEPROM_M95P32_EEPROM_H_ */
