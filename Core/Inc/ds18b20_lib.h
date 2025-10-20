//
// Created by Administrator on 2025/10/15.
//

#ifndef CUSTOMHID_DS18B20_LIB_H
#define CUSTOMHID_DS18B20_LIB_H

#include "main.h"

#define CMD_Search_Rom 0xF0
#define CMD_Read_Rom 0x33
#define CMD_Match_Rom 0x55
#define CMD_Skip_Rom 0xCC
#define CMD_Alarm_Rom 0xEC
#define CMD_Search_Rom 0xF0
#define CMD_ConvertT 0x44
#define CMD_Read_Scratchpad 0xBE
#define CMD_Copy_Scratchpad 0x48
#define CMD_Recall_EEP 0xB8
#define CMD_Read_Power_Supply 0xB4


#define STEP_RESET 0x01
#define STEP_WRITE_ROM 0x05
#define STEP_WRITE_CMD 0x06
#define STEP_READ_DATA 0x07
#define STEP_SEARCH_ROM 0x08
#define STEP_SEARCH_ROM1 (STEP_SEARCH_ROM + 1)
#define STEP_SEARCH_ROM2 (STEP_SEARCH_ROM1 + 1)
#define STEP_READ_T 0x0B
#define STEP_READ 0x0C
#define STEP_WRITE 0x0E


#define LIST_STEP_0 (4 * 0)
#define LIST_STEP_1 (4 * 1)
#define LIST_STEP_2 (4 * 2)
#define LIST_STEP_3 (4 * 3)
#define LIST_STEP_4 (4 * 4)
#define LIST_STEP_5 (4 * 5)
#define LIST_STEP_6 (4 * 6)
#define LIST_STEP_7 (4 * 7)

#define LIST_CMD_0 (8 * 0)
#define LIST_CMD_1 (8 * 1)
#define LIST_CMD_2 (8 * 2)
#define LIST_CMD_3 (8 * 3)

#define SLOT_TIME_START 5L
#define SLOT_TIME_READ 5L
#define SLOT_TIME_WRITE 60L

typedef enum {
    BUS_OK,
    BUS_ERROR,
    BUS_NO_DEVICE,
} DS18B20_STATE;

/* USB Device handle structure */
typedef struct {
    uint8_t step; /*!< 程序步骤 */
    uint8_t step_return; /*!< 读写返回程序步骤 */
    uint8_t cmd; /*!< 命令 */
    uint8_t loop_times; /*!< 循环次数 */
    uint8_t index; /*!< 当前循环次数 */

    uint32_t step_list; /*!< 流程列表 */
    uint32_t loop_list; /*!< 循环次数列表 */
    uint32_t cmd_list; /*!< 命令列表 */

    uint32_t bit; /*!< 读写位. */
    uint8_t conflict; /*!< 冲突位置. */
    float_t temperature; /*!< 温度解析. */

    DS18B20_STATE state; /*!< 状态 */
    union {
        struct {
            uint64_t rom; /*!< ROM参数 */
            uint8_t reserve[8];
        };
        uint8_t data[16]; /*!< data数据 */

        struct {
            int16_t t;
            uint8_t th;
            uint8_t tl;
            uint8_t cfg;
            uint8_t reserved[3];
            uint8_t crc;
        };
    };


    void (*push_low)(void); /*!< PushLow 接口 */

    void (*push_high)(void); /*!< PushHigh 接口 */

    uint32_t (*read_bus)(void); /*!< ReadBus 接口 */

    void (*delay_callback)(uint32_t us);
} DS18B20_HandleTypeDef;


extern void ds18b20_ct(DS18B20_HandleTypeDef *pdev);

extern void ds18b20_read(DS18B20_HandleTypeDef *pdev);

extern void ds18b20_read_rom(DS18B20_HandleTypeDef *pdev);

extern void ds18b20_get_temperature(DS18B20_HandleTypeDef *pdev);

//extern DS18B20_HandleTypeDef pdev;

extern void ds18b20_timer_interrupt_callback(DS18B20_HandleTypeDef *pdev);

extern void ds18b20_init_register(DS18B20_HandleTypeDef *pdev,
                                  void (*push_high)(void),
                                  void (*push_low)(void),
                                  uint32_t (*read_bus)(void),
                                  void (*delay)(uint32_t us));

#endif //CUSTOMHID_DS18B20_LIB_H
