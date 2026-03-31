#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/types.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/gatt.h>

static const struct gpio_dt_spec step_pin = GPIO_DT_SPEC_GET(DT_ALIAS(stepper_step), gpios);
static const struct gpio_dt_spec dir_pin = GPIO_DT_SPEC_GET(DT_ALIAS(stepper_dir), gpios);
static const struct gpio_dt_spec en_pin = GPIO_DT_SPEC_GET(DT_ALIAS(stepper_enable), gpios);

/* Create a parameter struct for connectable, name-including advertising */
static const struct bt_le_adv_param *adv_param = 
    BT_LE_ADV_PARAM(BT_LE_ADV_OPT_CONN | BT_LE_ADV_OPT_SCANNABLE,
                    BT_GAP_ADV_FAST_INT_MIN_2,
                    BT_GAP_ADV_FAST_INT_MAX_2,
                    NULL);

/* Standard Advertising Data (Flags) */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
};

/* Scan Response Data (This is where the Name lives now) */
static const struct bt_data sd[] = {
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};


static uint32_t step_delay_us = 200; // Default speed

/* --- TMC2209 UART Helper --- */
void tmc_write_reg(uint8_t addr, uint32_t val) {
    // Basic TMC2209 Write Packet: [Sync, SlaveAddr, RegAddr, Data(4 bytes), CRC]
    // In a real project, use a library or manual UART byte-banging here.
    // Address 0x6C is CHOPCONF (Microsteps/StealthChop)
    // Address 0x10 is IHOLD_IRUN (Current)
}

/* --- BLE Speed Characteristic Callback --- */
static ssize_t write_speed(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			                 const void *buf, uint16_t len, uint16_t offset, uint8_t flags) {
    uint8_t val = *((uint8_t *)buf);
    if (val == 0) step_delay_us = 0; // Stop
    else step_delay_us = 2000 / val; // Map 1-255 to delay
    return len;
}

/* Define BLE Service (Simplified) */
BT_GATT_SERVICE_DEFINE(stepper_svc,
	BT_GATT_PRIMARY_SERVICE(BT_UUID_DECLARE_16(0x1234)),
	BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_16(0x5678),
			       BT_GATT_CHRC_WRITE, BT_GATT_PERM_WRITE,
			       NULL, write_speed, NULL),
);

void main(void) {
    gpio_pin_configure_dt(&step_pin, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&dir_pin, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&en_pin, GPIO_OUTPUT_ACTIVE);

    gpio_pin_set_dt(&en_pin, 0);

    //tmc_write_reg(0x10, 0x00071703); // Current: IRUN=23, IHOLD=3
    //tmc_write_reg(0x6C, 0x10000053); // Microsteps: 16, MRES=4 (0100)

    bt_enable(NULL);
    //bt_le_adv_start(BT_LE_ADV_CONN_NAME, NULL, 0, NULL, 0);
    bt_le_adv_start(adv_param, NULL, 0, NULL, 0);

    while (1) {
        if (step_delay_us > 0) {
            gpio_pin_toggle_dt(&step_pin);
            k_usleep(step_delay_us);
        } else {
            k_sleep(K_MSEC(10));
        }
    }
    return 0;
}