#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/devicetree.h>

#define DEVICE_NAME CONFIG_BT_DEVICE_NAME
#define DEVICE_NAME_LEN (sizeof(DEVICE_NAME) - 1)

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

const struct device *bmp280 = DEVICE_DT_GET_ONE(bosch_bme280);

#define SENSOR_TYPE     0X01

//7639a585-9cf8-441f-b88b-ff4935980e71

static uint8_t srv_data128[19] = {
        0x71, 0x0e, 0x98, 0x35,
        0x49, 0xff, 0x8b, 0xb8,
        0x1f, 0x44, 0xf8, 0x9c,
        0x85, 0xa5, 0x39, 0x76,
        SENSOR_TYPE, 0x00, 0x00};

static const struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
        BT_DATA(BT_DATA_SVC_DATA128, srv_data128, sizeof(srv_data128)),
};

static const struct bt_data sd[] = {
        BT_DATA(BT_DATA_NAME_COMPLETE, DEVICE_NAME, DEVICE_NAME_LEN),
};

static void bmp280_work_handler(struct k_work *work)
{
        struct sensor_value temp;
        int err = 0;

        err = sensor_sample_fetch(bmp280);
        if (err) {
                LOG_ERR("Sensor sample update error: %d", err);
                return;
        }

        err = sensor_channel_get(bmp280, SENSOR_CHAN_AMBIENT_TEMP, &temp);
        if (err) {
                LOG_ERR("Cannot read temperature channel: %d", err);
                return;
        }

        int32_t centi = temp.val1 * 100 + temp.val2 / 10000;
        int16_t temp_centi = (int16_t)centi;

        memcpy(&srv_data128[17], &temp_centi, sizeof(temp_centi));

        LOG_HEXDUMP_INF(srv_data128, sizeof(srv_data128), "Service data");

        err = bt_le_adv_update_data(ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
        if (err) {
                LOG_ERR("Advertising data update failed (err %d)", err);
                return;
        }
        else {
                LOG_INF("Advertising data updated : %0.2f", sensor_value_to_double(&temp));
        }
}

K_WORK_DEFINE(bmp280_work, bmp280_work_handler);

static void bmp280_timer_handler(struct k_timer *timer_id)
{
        k_work_submit(&bmp280_work);
}

K_TIMER_DEFINE(bmp280_timer, bmp280_timer_handler, NULL);

static void bt_ready(int err)
{

        if (err) {
                LOG_ERR("Bluetooth init failed (err %d)", err);
                return;
        }

        err = bt_le_adv_start(BT_LE_ADV_NCONN_IDENTITY, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
        if (err) {
                LOG_ERR("Advertising failed to start (err %d)", err);
                return;
        }

        LOG_INF("Advertising successfully started");
}

int main(void)
{
        int err = 0;

        if (!device_is_ready(bmp280)) {
                LOG_ERR("BMP280 device not ready");
                return 0;
        }

        err = bt_enable(bt_ready);
        if (err) {
                LOG_ERR("Bluetooth init failed (err %d)", err);         
        }

        k_timer_start(&bmp280_timer, K_SECONDS(1), K_SECONDS(5));

        return 0;
}
