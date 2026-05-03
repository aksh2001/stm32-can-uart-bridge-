/*
 * bms_serial_can_communication_update.c
 *
 *  Created on: Jan 6, 2022
 *      Author: Admin
 */

#include "main.h"
#include "bms_serial_can_communication_update.h"

///*wait for the transfer complete, using dirty delay*/
//int16_t check_CAN_StatusUsingDirtydelay(uint32_t loopCounts, uint32_t waitCounts)
//{
//	/*check transfer status using dirty delay*/
//	for(CAN_StatusCheckCounter = 0; CAN_StatusCheckCounter < loopCounts; CAN_StatusCheckCounter++)
//	{
//		CAN_TransferStatus =  HAL_FDCAN_IsTxBufferMessagePending(HAL_CAN, FDCAN_TX_BUFFER0);
//
//		if(CAN_TransferStatus == 0 )
//		{
//			break;
//		}
//
//		for(volatile uint32_t delayCounter = 0; delayCounter < waitCounts; delayCounter++)
//		{
//			;
//		}
//	}
//
//	return CAN_TransferStatus;
//}

int16_t send_BMS_DataToClientThrough_CAN(void)
{
	int16_t returnStatus = 0;

//	/*1st frame is sent i.e. indexNumber @0x01*/
//	CAN_Tx_Data[0] = 0x01;
//	CAN_Tx_Data[1] = 0;
//	CAN_Tx_Data[2] = 0;
//	CAN_Tx_Data[3] = 0;
//	CAN_Tx_Data[4] = 0;
//	CAN_Tx_Data[5] = 0;
//	CAN_Tx_Data[6] = 0;
//	CAN_Tx_Data[7] = 0;
//
//	TxHeader.Identifier = 0x1801A1F1;
//	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);
//
//	/*check for dirty delay to complete the CAN data transfer*/
//	returnStatus = check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	return returnStatus;
}

