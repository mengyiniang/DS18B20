//
// Created by Administrator on 2025/10/15->
//

#include "ds18b20_lib.h"



/**
  * @brief  next step
  * @param pdev: Device handle
  * @retval None
  */
__INLINE static void ds18b20_step_next(DS18B20_HandleTypeDef *pdev) {
    pdev->cmd = pdev->cmd_list & 0xFF;
    pdev->cmd_list = pdev->cmd_list >> 8;
    pdev->step = pdev->step_list & 0x0F;
    pdev->step_return = pdev->step;
    pdev->step_list = pdev->step_list >> 4;
    pdev->loop_times = (pdev->loop_list & 0x0F) << 3;
    pdev->loop_list = pdev->loop_list >> 4;
    pdev->index = 0;
}

/**
  * @brief  start transmission
  * @param pdev: Device handle
  * @retval None
  */
__INLINE static void ds18b20_start_transmission(DS18B20_HandleTypeDef *pdev) {
    pdev->delay_callback(SLOT_TIME_START);
    pdev->push_low();
}

/**
  * @brief  standby
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_00(DS18B20_HandleTypeDef *pdev) {
    ;
}

/**
  * @brief  reset DS18B20 / step 1: push up bus, [check bus ok]
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_01(DS18B20_HandleTypeDef *pdev) {
    pdev->delay_callback(SLOT_TIME_START);
    pdev->push_high();
    pdev->step = 2;
    pdev->state = BUS_OK;
}

/**
  * @brief   reset DS18B20 / step 2: reset
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_02(DS18B20_HandleTypeDef *pdev) {
    if (pdev->read_bus()) {
        pdev->delay_callback(600);
        pdev->push_low();
        pdev->step = 3;
    } else {
        pdev->state = BUS_ERROR;
        pdev->step = 0;
    }
}

/**
  * @brief  reset DS18B20 / step 3: reset ok --> Wait device push Low
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_03(DS18B20_HandleTypeDef *pdev) {
    pdev->delay_callback(50);
    pdev->push_high();
    pdev->step = 4;
}

/**
  * @brief  reset DS18B20 / step 4: reset ok --> Next
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_04(DS18B20_HandleTypeDef *pdev) {
    if (pdev->read_bus() == 0) {
        pdev->delay_callback(650);
        pdev->index = 0;
        ds18b20_step_next(pdev);
    } else {
        pdev->state = BUS_NO_DEVICE;
        pdev->step = 0;
    }
}

/**
  * @brief write rom
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_05(DS18B20_HandleTypeDef *pdev) {
    if (pdev->loop_times > pdev->index) {
        ds18b20_start_transmission(pdev);
        pdev->step_return = STEP_WRITE_ROM;
        pdev->step = STEP_WRITE;
        pdev->bit = (pdev->rom >> pdev->index) & 0x01;
        pdev->index++;
    } else {
        pdev->delay_callback(SLOT_TIME_START);
        ds18b20_step_next(pdev);
    }
}


/**
  * @brief write command
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_06(DS18B20_HandleTypeDef *pdev) {
    if (pdev->loop_times > pdev->index) {
        ds18b20_start_transmission(pdev);
        pdev->step_return = STEP_WRITE_CMD;
        pdev->step = STEP_WRITE;
        pdev->bit = (pdev->cmd >> pdev->index) & 0x01;
        pdev->index++;
    } else {
        pdev->delay_callback(SLOT_TIME_START);
        ds18b20_step_next(pdev);
    }
}

/**
  * @brief read data
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_07(DS18B20_HandleTypeDef *pdev) {
    if (pdev->index >= 1) {
        uint8_t tmp = pdev->index - 1;
        uint8_t num = tmp >> 3;
        uint8_t bit = tmp & 0x07;
        pdev->data[num] |= pdev->bit << bit;
    }


    if (pdev->loop_times > pdev->index) {
        ds18b20_start_transmission(pdev);
        pdev->step_return = STEP_READ_DATA;
        pdev->step = STEP_READ;
        pdev->index++;
    } else {
        pdev->delay_callback(SLOT_TIME_START);
        pdev->temperature = ((float_t) pdev->t) / 16.0f;
        ds18b20_step_next(pdev);
    }
}

/**
  * @brief search rom
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_08(DS18B20_HandleTypeDef *pdev) {
    if (pdev->loop_times > pdev->index) {
        ds18b20_start_transmission(pdev);
        pdev->step_return = STEP_SEARCH_ROM1;
        pdev->step = STEP_READ;
    } else {
        pdev->delay_callback(SLOT_TIME_START);
        ds18b20_step_next(pdev);
    }
}

static void ds18b20_step_09(DS18B20_HandleTypeDef *pdev) {
    ds18b20_start_transmission(pdev);
    pdev->step_return = STEP_SEARCH_ROM2;
    pdev->step = STEP_READ;
    pdev->data[14] = (uint8_t) pdev->bit;
}

static void ds18b20_step_10(DS18B20_HandleTypeDef *pdev) {
    ds18b20_start_transmission(pdev);
    pdev->step_return = STEP_SEARCH_ROM;
    pdev->step = STEP_WRITE;
    pdev->bit = pdev->bit ^ 0x01;
    if (pdev->data[14] != (uint8_t) pdev->bit) {
        if (pdev->conflict < pdev->index) {
            // 当前位置有冲突 先走0 并且标记
            pdev->bit = 0;
            pdev->conflict = pdev->index;
        } else {
            // 之前这个位置有冲突 第二次进入 写1
            pdev->bit = 1;
        }
    }
    uint8_t num = pdev->index >> 3;
    uint8_t bit = pdev->index & 0x07;
    pdev->data[num] |= pdev->bit << bit;
    pdev->index++;
}

/**
  * @brief Waiting for conversion to complete
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_11(DS18B20_HandleTypeDef *pdev) {
    if (pdev->bit == 0) {
        pdev->delay_callback(50000);
        ds18b20_start_transmission(pdev);
        pdev->step_return = STEP_READ_T;
        pdev->step = STEP_READ;
    } else {
        ds18b20_read(pdev);
    }
}


/**
  * @brief read bit
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_12(DS18B20_HandleTypeDef *pdev) {
    pdev->delay_callback(SLOT_TIME_READ);
    pdev->push_high();
    pdev->step += 1;
}

static void ds18b20_step_13(DS18B20_HandleTypeDef *pdev) {
    pdev->delay_callback(65);
    pdev->bit = pdev->read_bus();
    pdev->step = pdev->step_return;
}

/**
  * @brief write bit
  * @param pdev: Device handle
  * @retval None
  */
static void ds18b20_step_14(DS18B20_HandleTypeDef *pdev) {
    pdev->delay_callback(SLOT_TIME_WRITE);
    if (pdev->bit) {
        pdev->push_high();
    } else {
        pdev->push_low();
    }
    pdev->step += 1;
}

static void ds18b20_step_15(DS18B20_HandleTypeDef *pdev) {
    pdev->push_high();
    pdev->delay_callback(15);
    pdev->step = pdev->step_return;
}


static void (*p[16])(DS18B20_HandleTypeDef *pdev) = {
        ds18b20_step_00, ds18b20_step_01,
        ds18b20_step_02, ds18b20_step_03,
        ds18b20_step_04, ds18b20_step_05,
        ds18b20_step_06, ds18b20_step_07,
        ds18b20_step_08, ds18b20_step_09,
        ds18b20_step_10, ds18b20_step_11,
        ds18b20_step_12, ds18b20_step_13,
        ds18b20_step_14, ds18b20_step_15,
};

void ds18b20_init_register(DS18B20_HandleTypeDef *pdev,
                           void (*push_high)(void),
                           void (*push_low)(void),
                           uint32_t (*read_bus)(void),
                           void (*delay_callback)(uint32_t us)) {
    pdev->push_high = push_high;
    pdev->push_low = push_low;
    pdev->read_bus = read_bus;
    pdev->delay_callback = delay_callback;
}

void ds18b20_timer_interrupt_callback(DS18B20_HandleTypeDef *pdev) {
    pdev->step &= 0x0f;
    p[pdev->step](pdev);
}

void ds18b20_ct(DS18B20_HandleTypeDef *pdev) {
    pdev->cmd_list = CMD_Skip_Rom << LIST_CMD_0;
    pdev->step_list = STEP_WRITE_CMD << LIST_STEP_0;
    pdev->loop_list = 1 << LIST_STEP_0;

    pdev->cmd_list |= CMD_ConvertT << LIST_CMD_1;
    pdev->step_list |= STEP_WRITE_CMD << LIST_STEP_1;
    pdev->loop_list |= 1 << LIST_STEP_1;

    pdev->rom = 0;
    pdev->crc = 0;

    pdev->step = STEP_RESET;
    ds18b20_timer_interrupt_callback(pdev);
}

void ds18b20_read(DS18B20_HandleTypeDef *pdev) {
    pdev->cmd_list = CMD_Skip_Rom << LIST_CMD_0;
    pdev->step_list = STEP_WRITE_CMD << LIST_STEP_0;
    pdev->loop_list = 1 << LIST_STEP_0;

    pdev->cmd_list |= CMD_Read_Scratchpad << LIST_CMD_1;
    pdev->step_list |= STEP_WRITE_CMD << LIST_STEP_1;
    pdev->loop_list |= 1 << LIST_STEP_1;

    pdev->step_list |= STEP_READ_DATA << LIST_STEP_2;
    pdev->loop_list |= 9 << LIST_STEP_2;

    pdev->rom = 0;
    pdev->crc = 0;

    pdev->step = STEP_RESET;
    ds18b20_timer_interrupt_callback(pdev);
}

void ds18b20_read_rom(DS18B20_HandleTypeDef *pdev) {
    pdev->cmd_list = CMD_Search_Rom << LIST_CMD_0;
    pdev->step_list = STEP_WRITE_CMD << LIST_STEP_0;
    pdev->loop_list = 1 << LIST_STEP_0;

    pdev->step_list |= STEP_SEARCH_ROM << LIST_STEP_1;
    pdev->loop_list |= 8 << LIST_STEP_1;

    pdev->rom = 0;
    pdev->crc = 0;

    pdev->step = STEP_RESET;
    ds18b20_timer_interrupt_callback(pdev);
}

void ds18b20_get_temperature(DS18B20_HandleTypeDef *pdev) {
    pdev->cmd_list = CMD_Skip_Rom << LIST_CMD_0;
    pdev->step_list = STEP_WRITE_CMD << LIST_STEP_0;
    pdev->loop_list = 1 << LIST_STEP_0;

    pdev->cmd_list |= CMD_ConvertT << LIST_CMD_1;
    pdev->step_list |= STEP_WRITE_CMD << LIST_STEP_1;
    pdev->loop_list |= 1 << LIST_STEP_1;

    pdev->step_list |= STEP_READ_T << LIST_STEP_2;

    pdev->rom = 0;
    pdev->crc = 0;

    pdev->step = STEP_RESET;
    ds18b20_timer_interrupt_callback(pdev);
}


/**********************************************************************************************************
*ROM命令
总线主控器检测到存在脉冲后，可以发出ROM命令。这些命令对每个从属设备的唯一64位ROM代码进行操作，如果1-Wire总线上存在多个设备，
则允许主设备单独选择一个特定的设备。这些命令还允许主控器确定总线上存在多少和什么类型的设备，或者是否有任何设备经历了报警情况。
有五个ROM命令，每个命令的长度为8位。在发出DS18B20功能命令之前，主设备必须发出适当的ROM命令。ROM命令操作的流程图如图13所示。
*/

/**
*搜索Rom[F0h]
当系统最初通电时，主设备必须识别总线上所有从设备的ROM代码，这允许主设备确定从设备的数量及其设备类型。主设备通过消除过程学习ROM代码，
该过程要求主设备根据需要多次执行搜索ROM循环（即搜索ROM命令，然后进行数据交换），以识别所有从属设备。
如果总线上只有一个从站，则可以使用更简单的Read ROM[33h]命令来代替Search ROM进程。有关搜索ROM程序的详细说明，
请参阅应用说明937：iButton®标准书。在每个搜索ROM周期后，总线主控器必须返回事务序列中的步骤1（初始化）。
*/

/**
*Read Rom[33h]
此命令只能在总线上有一个从站时使用。它允许总线主控器在不使用搜索ROM程序的情况下读取从机的64位ROM代码。
如果在总线上存在多个从属设备时使用此命令，则当所有从属设备试图同时响应时，将发生数据冲突。
*/

/**
*匹配Rom[55H]
匹配ROM命令后面是64位ROM代码序列，允许总线主控器在多点或单点总线上寻址特定的从属设备。
只有与64位ROM代码序列完全匹配的从属设备才会响应主设备发出的功能命令；
总线上的所有其他从属设备将等待重置脉冲。
*/

/**
*跳过Rom[CCh]
主机可以使用此命令同时寻址总线上的所有设备，而无需发送任何ROM代码信息。
例如，主设备可以通过发出Skip ROM命令和Convert T[44h]命令，使总线上的所有DS18B20同时执行温度转换。
请注意，只有当总线上只有一个从属设备时，Read Scratchpad[BEh]命令才能跟随Skip ROM命令。
在这种情况下，通过允许主设备从从设备读取而不发送数据，可以节省时间该设备的64位ROM代码。如果存在多个从属设备，
则Skip ROM命令和Read Scratchpad命令将导致总线上的数据冲突，因为多个设备将尝试同时传输数据。
*/

/**
*报警搜索[ECh]
此命令的操作与搜索ROM命令的操作相同，除了只有具有设置报警标志的从属设备才会响应。此命令允许主设备确定是否遇到任何DS18B20
最近一次温度转换期间的报警状态。在每个报警搜索周期（即报警搜索命令后进行数据交换）之后，总线主控器必须返回事务序列中的步骤1（初始化）。
有关报警标志操作的说明，请参阅操作-报警信号部分。
*/


/***************************************************************************************************************
*DS18B20功能命令
在总线主控器使用ROM命令对它希望与之通信的DS18B20进行寻址之后，
主机可以发出DS18B20功能命令之一。这些命令允许主机对DS18B20的暂存存储器进行写入和读取，
启动温度转换并确定电源模式。下面描述的DS18B20功能命令在表3中进行了总结，并由图14中的流程图进行了说明。
*/

/**
*转换T[44h]
此命令启动单个温度转换。
转换后，产生的热数据存储在暂存存储器中的2字节温度寄存器中，DS18B20返回其低功耗空闲状态。
如果设备在寄生电源模式下使用，则在发出此命令后10μs（最大）内，主设备必须在转换期间（tCONV）在1-Wire总线上启用强上拉，
如DS18B20供电部分所述。如果DS18B20由外部电源供电，主设备可以在Convert T命令后发出读取时隙，DS18B20将在温度转换过程中发送0作为响应，
在转换完成时发送1作为响应。在寄生电源模式下，由于转换过程中总线被强上拉拉，因此无法使用这种通知技术。
*/

/**
*写字板[4Eh]
此命令允许主机将3个字节的数据写入DS18B20的草稿行。第一个数据字节写入TH寄存器（草稿行的字节2），
第二个字节写入TL寄存器（字节3），第三个字节写入配置寄存器（字节4）。数据必须首先传输最低有效位。
在主设备发出重置之前，必须写入所有三个字节，否则数据可能会损坏。
*/

/**
*阅读Scratchpad[BEh]
此命令允许主控读取草稿行的内容。数据传输从字节0的最低有效位开始，并通过草稿行继续，直到读取第9个字节（字节8-CRC）。
如果只需要部分草稿行数据，主机可以随时发出重置以终止读取。
*/

/**
*复制刮刮板[48h]
此命令将草稿行TH、TL和配置寄存器（字节2、3和4）的内容复制到EEPROM。
如果设备在寄生电源模式下使用，则在发出此命令后10μs（最大值）内，主设备必须在1-Wire总线上启用强上拉至少10ms，如DS18B20通电部分所述。
*/

/**
*召回E2[B8h]
此命令从EEPROM中调用报警触发值（TH和TL）和配置数据，并将数据分别存储在暂存存储器的字节2、3和4中。
主设备可以在Recall E2命令后发出读取时隙，DS18B20将通过在召回过程中发送0和在召回完成时发送1来指示召回状态。
加电时会自动进行召回操作，因此一旦设备通电，草稿栏中就会有有效数据。
*/

/**
*读取电源[B4h]
主设备发出此命令，然后是读取时隙，以确定总线上是否有任何DS18B20正在使用寄生电源。
在读取时隙期间，寄生供电的DS18B20将总线拉低，外部供电的DS18B20将使总线保持高电平。
有关此命令的使用信息，请参阅DS18B20的通电部分。
*/
