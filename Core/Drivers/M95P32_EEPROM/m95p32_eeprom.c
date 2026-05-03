/*
 * m95p32_eeprom.c
 *
 *  Created on: 09-Nov-2023
 *      Author: Admin
 */

#include "main.h"
#include "wec_std_library.h"
#include "peripherals.h"
#include "board_defines.h"
#include "bms_config.h"

#include "m95p32_eeprom.h"

extern SPI_HandleTypeDef hspi2;
static SPI_HandleTypeDef * HAL_SPI = &hspi2;

static uint8_t SPI_TxBuffer[520];
static uint8_t SPI_RxBuffer[520];

static uint8_t tempBuffer[5];
uint16_t returnStatus;

extern Struct_M95P32_EEPROM_Status M95P32_EEPROM_Status;

/* SPI Chip Select */
static void SELECT(void)
{
  HAL_GPIO_WritePin(EEPROM_CS_GPIO_Port, EEPROM_CS_Pin, GPIO_PIN_RESET);
}

/* SPI Chip Deselect */
static void DESELECT(void)
{
  HAL_GPIO_WritePin(EEPROM_CS_GPIO_Port, EEPROM_CS_Pin, GPIO_PIN_SET);
}

/*wait for transfer complete using dirty delay*/
static uint16_t checkStatusUsingDirtydelay_SPI(uint32_t loopCounts, uint32_t waitCounts)
{
	/*counter & status  variable for dirty delay*/
	static uint32_t SPI_StatusCheckCounter;		/*static is used to reserve space in data memory*/
	static uint16_t SPI_TransferStatus;

	/*check transfer status using dirty delay*/
	for(SPI_StatusCheckCounter = 0; SPI_StatusCheckCounter < loopCounts; SPI_StatusCheckCounter++)
	{
		SPI_TransferStatus =  HAL_SPI_GetState(HAL_SPI);

		if(SPI_TransferStatus == HAL_SPI_STATE_READY)
		{
			return 0;
		}
		else if((SPI_TransferStatus == HAL_SPI_STATE_RESET) || (SPI_TransferStatus == HAL_SPI_STATE_ERROR))
		{
			return 2;
		}

		for(volatile uint32_t delayCounter = 0; delayCounter < waitCounts; delayCounter++)
		{
				;
		}
	}
	return 1;
}

uint16_t M95P32_EEPROM_ReadStatus(Struct_M95P32_EEPROM_Status *M95P32_EEPROM_Status)
{

	/*****Read status register section start*****/
	SPI_TxBuffer[0] = M95P32_EEPROM_CMD_RDSR;
	SELECT();
	returnStatus = HAL_SPI_TransmitReceive_IT(HAL_SPI, SPI_TxBuffer, SPI_RxBuffer, 2);
	/*check for dirty delay to complete the SPI data transfer*/
	checkStatusUsingDirtydelay_SPI(100, 50);
	DESELECT();

	if(returnStatus == 0)
	{
		M95P32_EEPROM_Status->status_SRWD 	= (SPI_RxBuffer[1] >> 7) & 0x01;
		M95P32_EEPROM_Status->status_TB 	= (SPI_RxBuffer[1] >> 6) & 0x01;
		M95P32_EEPROM_Status->status_BP 	= (SPI_RxBuffer[1] >> 2) & 0x07;
		M95P32_EEPROM_Status->status_WEL 	= (SPI_RxBuffer[1] >> 1) & 0x01;
		M95P32_EEPROM_Status->status_WIP 	= (SPI_RxBuffer[1] >> 0) & 0x01;
	}
	/*****Read status register section end*****/

	/*****Read configuration & safety register section start*****/
	SPI_TxBuffer[0] = M95P32_EEPROM_CMD_RDCR;
	SELECT();
	returnStatus = HAL_SPI_TransmitReceive_IT(HAL_SPI, SPI_TxBuffer, SPI_RxBuffer, 3);
	/*check for dirty delay to complete the SPI data transfer*/
	checkStatusUsingDirtydelay_SPI(100, 50);
	DESELECT();

	if(returnStatus == 0)
	{
		M95P32_EEPROM_Status->configuration_DRV 	= (SPI_RxBuffer[1] >> 5) & 0x03;
		M95P32_EEPROM_Status->configuration_LID 	= (SPI_RxBuffer[1] >> 0) & 0x01;

		M95P32_EEPROM_Status->safety_PAMAF 	= (SPI_RxBuffer[2] >> 7) & 0x01;
		M95P32_EEPROM_Status->safety_PUF 	= (SPI_RxBuffer[2] >> 6) & 0x01;
		M95P32_EEPROM_Status->safety_ERF 	= (SPI_RxBuffer[2] >> 5) & 0x07;
		M95P32_EEPROM_Status->safety_PRF 	= (SPI_RxBuffer[2] >> 4) & 0x01;
		M95P32_EEPROM_Status->status_ECC1C 	= (SPI_RxBuffer[2] >> 3) & 0x01;
		M95P32_EEPROM_Status->status_ECC2C 	= (SPI_RxBuffer[2] >> 2) & 0x01;
		M95P32_EEPROM_Status->status_ECC3D 	= (SPI_RxBuffer[2] >> 1) & 0x01;
		M95P32_EEPROM_Status->status_ECC3DS = (SPI_RxBuffer[2] >> 0) & 0x01;
	}
	/*****Read configuration & safety register section end*****/

	/*****Volatile register read section start*****/
	SPI_TxBuffer[0] = M95P32_EEPROM_CMD_RDVR;
	SELECT();
	returnStatus = HAL_SPI_TransmitReceive_IT(HAL_SPI, SPI_TxBuffer, SPI_RxBuffer, 2);
	/*check for dirty delay to complete the SPI data transfer*/
	checkStatusUsingDirtydelay_SPI(100, 50);
	DESELECT();

	if(returnStatus == 0)
	{
		M95P32_EEPROM_Status->volatileRegister_BUFEN 	= (SPI_RxBuffer[1] >> 1) & 0x01;
		M95P32_EEPROM_Status->volatileRegister_BUFLD 	= (SPI_RxBuffer[1] >> 0) & 0x01;
	}
	/*****Volatile register read section end*****/

	return returnStatus;
}

uint16_t M95P32_EEPROM_WriteOnlyCommand(uint8_t command)
{
	SPI_TxBuffer[0] = command;
	/*Select and hold slave line low*/
	SELECT();
	returnStatus = HAL_SPI_TransmitReceive_IT(HAL_SPI, SPI_TxBuffer, SPI_RxBuffer, 1);
	/*check for dirty delay to complete the SPI data transfer*/
	checkStatusUsingDirtydelay_SPI(100, 50);
    /*Release slave selection line*/
	DESELECT();

	for(uint8_t counter = 0; counter < 100; counter++)
	{
		M95P32_EEPROM_ReadStatus(&M95P32_EEPROM_Status);

		if(M95P32_EEPROM_Status.status_WIP == 0)
		{
			counter = 100;
			break;
		}

		HAL_Delay(1);
	}

	return returnStatus;
}

uint16_t M95P32_EEPROM_WriteCommandWithData(uint8_t command, uint8_t *buffer, uint16_t size)
{
	if((size < 1) || (size >= M95P32_EEPROM_PAGE_SIZE))
	{
		return 1;
	}

	M95P32_EEPROM_WriteOnlyCommand(M95P32_EEPROM_CMD_WREN);

	for(uint8_t counter = 0; counter < 100; counter++)
	{
		M95P32_EEPROM_ReadStatus(&M95P32_EEPROM_Status);

		if((M95P32_EEPROM_Status.status_WIP == 0) && (M95P32_EEPROM_Status.status_WEL == 1))
		{
			counter = 100;
			break;
		}

		HAL_Delay(1);
	}

	SPI_TxBuffer[0] = command;

	for(uint16_t counter = 1; counter <= size; counter ++)
	{
		SPI_TxBuffer[counter] = buffer[counter - 1];
	}

	/*Select and hold slave line low*/
	SELECT();
	returnStatus = HAL_SPI_TransmitReceive_IT(HAL_SPI, SPI_TxBuffer, SPI_RxBuffer, (size + 1));
	/*check for dirty delay to complete the SPI data transfer*/
	checkStatusUsingDirtydelay_SPI(100, 50);
    /*Release slave selection line*/
	DESELECT();

	for(uint8_t counter = 0; counter < 100; counter++)
	{
		M95P32_EEPROM_ReadStatus(&M95P32_EEPROM_Status);

		if(M95P32_EEPROM_Status.status_WIP == 0)
		{
			counter = 100;
			break;
		}

		HAL_Delay(1);
	}

	return returnStatus;
}

uint16_t M95P32_EEPROM_ReadCommandWithData(uint8_t *txBuffer, uint16_t txSize, uint8_t *rxBuffer, uint16_t rxSize)
{
	if((rxSize < 1) || (rxSize >= M95P32_EEPROM_PAGE_SIZE) || (txSize < 1) || (txSize >= M95P32_EEPROM_PAGE_SIZE))
	{
		return 1;
	}

	WEC_STD_Library_memcpy(SPI_TxBuffer, txBuffer, txSize);

	/*Select and hold slave line low*/
	SELECT();
	returnStatus = HAL_SPI_TransmitReceive_IT(HAL_SPI, SPI_TxBuffer, SPI_RxBuffer, (rxSize + txSize));
	/*check for dirty delay to complete the SPI data transfer*/
	checkStatusUsingDirtydelay_SPI(100, 50);
    /*Release slave selection line*/
	DESELECT();

	for(uint8_t counter = 0; counter < 100; counter++)
	{
		M95P32_EEPROM_ReadStatus(&M95P32_EEPROM_Status);

		if(M95P32_EEPROM_Status.status_WIP == 0)
		{
			counter = 100;
			break;
		}

		HAL_Delay(1);
	}

	if(returnStatus == 0)
	{
		WEC_STD_Library_memcpy(rxBuffer, &SPI_RxBuffer[txSize], rxSize);
	}

	return returnStatus;
}

uint16_t M95P32_EEPROM_PageErase(uint32_t address)
{
	tempBuffer[0] = (address >> 16) & 0xFF;
	tempBuffer[1] = (address >> 8) & 0xFF;
	tempBuffer[2] = (address >> 0) & 0xFF;

	return M95P32_EEPROM_WriteCommandWithData(M95P32_EEPROM_CMD_PGER, tempBuffer, 3);
}

uint16_t M95P32_EEPROM_ChipErase()
{
	M95P32_EEPROM_WriteOnlyCommand(M95P32_EEPROM_CMD_WREN);

	for(uint8_t counter = 0; counter < 100; counter++)
	{
		M95P32_EEPROM_ReadStatus(&M95P32_EEPROM_Status);

		if((M95P32_EEPROM_Status.status_WIP == 0) && (M95P32_EEPROM_Status.status_WEL == 1))
		{
			counter = 100;
			break;
		}

		HAL_Delay(1);
	}

	return M95P32_EEPROM_WriteOnlyCommand(M95P32_EEPROM_CMD_CHER);
}

uint16_t M95P32_EEPROM_PinInitialization()
{
	HAL_SPI_DeInit(&hspi2);
	EEPROM_WP_Clear();
	EEPROM_HOLD_Clear();
	HAL_Delay(1);
	LDO_EN_LOW();
	HAL_Delay(5);

	LDO_EN_HIGH();
	HAL_Delay(2);
	HAL_SPI_Init(&hspi2);
	EEPROM_WP_Set();
	EEPROM_HOLD_Set();
	HAL_Delay(5);

	return 0;
}
