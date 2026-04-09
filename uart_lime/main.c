#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include<stdlib.h>

#include "nordic_common.h"
#include "nrf.h"
#include "app_error.h"
#include "ble.h"
#include "ble_hci.h"
#include "ble_srv_common.h"
#include "ble_advdata.h"
#include "ble_advertising.h"
#include "ble_conn_params.h"
#include "nrf_sdh.h"
#include "nrf_sdh_soc.h"
#include "nrf_sdh_ble.h"
#include "app_timer.h"
#include "nrf_delay.h"
#include "SEGGER_RTT.h"


#include "nrf_ble_scan.h"
#include "nrf_ble_scan.h"
#include "nrf_ble_gatt.h"
#include "nrf_pwr_mgmt.h"
#include "nrf_uart.h"
#include "app_uart.h"
#include "boards.h"
#include "ssd1305.h"



BLE_ADVERTISING_DEF(m_advertising);
static ble_advertising_init_t adv_init;
APP_TIMER_DEF(m_adv_timer);
void process_scanned_devices();

typedef enum {
    SCAN,
    SLEEP,
    ADV,
    SCANTIME,
    RSSI,
    COMPLETE
} config_state_t;

static config_state_t config_state = SCAN;
static bool config_done = false;

static void enter_low_power_sleep_mode(void);




static void scan_timer_handler(void * p_context);
#define RX_PIN_NUMBER  8    
#define TX_PIN_NUMBER  6    
#define RTS_PIN_NUMBER 5    
#define CTS_PIN_NUMBER 7    

//#define UART_RX_BUF_SIZE 256
//#define UART_TX_BUF_SIZE 256

#define APP_BLE_CONN_CFG_TAG    1    
#define APP_BLE_OBSERVER_PRIO   3    

#define MAX_DEVICES_TO_SCAN    10
//#define DEFAULT_RSSI_THRESHOLD -59   
static const uint8_t target_pattern[] = {0x49, 0x54};
#define TARGET_PATTERN_LEN sizeof(target_pattern)


typedef struct {
    uint8_t addr[6];         
    int8_t  rssi;             
    
} scanned_device_t;

static scanned_device_t m_devices[MAX_DEVICES_TO_SCAN];
static uint8_t m_device_count = 0;
static uint8_t m_max_devices = 6; 

static uint16_t m_scan_duration = 500;
static int8_t m_rssi_threshold = -59;
static uint16_t m_sleep_time = 1000;  
static uint16_t m_adv_time = 1000;    

NRF_BLE_SCAN_DEF(m_scan);

static void uart_print(const char* str)
{
    for (size_t i = 0; i < strlen(str); i++)
    {
        app_uart_put(str[i]);
    }
}
static void prompt_next_config()
{
    switch (config_state)
    {
        case SCAN:
            uart_print("Enter SCAN (number of top devices): ");
            break;
        case SLEEP:
            uart_print("Enter SLEEP (ms): ");
            break;
        case ADV:
            uart_print("Enter ADV (ms): ");
            break;
        case SCANTIME:
            uart_print("Enter SCANTIME (ms): ");
            break;
        case RSSI:
            uart_print("Enter RSSI threshold (e.g., -60): ");
            break;
        default:
            break;
    }
}
static void sort_devices_by_rssi(void)
{
    for (int i = 0; i < m_device_count - 1; i++) {
        for (int j = 0; j < m_device_count - i - 1; j++) {
            if (m_devices[j].rssi < m_devices[j + 1].rssi) {

                scanned_device_t temp = m_devices[j];
                m_devices[j] = m_devices[j + 1];
                m_devices[j + 1] = temp;
            }
        }
    }
}
static void advertising_init(void)
{
    uint32_t err_code;
    ble_advdata_t advdata;
    ble_advdata_t srdata;

    uint8_t adv_flags = BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE;
    ble_uuid_t adv_uuids[] = {{BLE_UUID_DEVICE_INFORMATION_SERVICE, BLE_UUID_TYPE_BLE}};

    memset(&advdata, 0, sizeof(advdata));
    
    advdata.name_type = BLE_ADVDATA_FULL_NAME;
    advdata.include_appearance = false;
    advdata.flags = adv_flags;

  
    static uint8_t custom_payload[] = "scanning";
    ble_advdata_manuf_data_t manuf_data;
    manuf_data.company_identifier = 0xFFFF;
    manuf_data.data.p_data = custom_payload;
    manuf_data.data.size = sizeof(custom_payload);

    advdata.p_manuf_specific_data = &manuf_data;

    memset(&srdata, 0, sizeof(srdata));
    srdata.uuids_complete.uuid_cnt = sizeof(adv_uuids) / sizeof(adv_uuids[0]);
    srdata.uuids_complete.p_uuids = adv_uuids;

    memset(&adv_init, 0, sizeof(adv_init));
    adv_init.advdata = advdata;
    adv_init.srdata = srdata;
    adv_init.config.ble_adv_fast_enabled = true;
    adv_init.config.ble_adv_fast_interval = 64;
    adv_init.config.ble_adv_fast_timeout = 0;
    adv_init.evt_handler = NULL;

    err_code = ble_advertising_init(&m_advertising, &adv_init);
    APP_ERROR_CHECK(err_code);
    ble_advertising_conn_cfg_tag_set(&m_advertising, APP_BLE_CONN_CFG_TAG);
}


static void advertising_start(void)
{
    ret_code_t err_code = ble_advertising_start(&m_advertising, BLE_ADV_MODE_FAST);
    APP_ERROR_CHECK(err_code);

    ssd1305_write_command(0xAF); // Re-enable OLED display
    ssd1305_clear_display();
    ssd1305_draw_string("Advertising started", 0, 2);

    uart_print("Advertising started\r\n");
}


static void advertising_stop(void)
{
    ret_code_t err_code = sd_ble_gap_adv_stop(m_advertising.adv_handle);
    if (err_code != NRF_SUCCESS && err_code != NRF_ERROR_INVALID_STATE)
    {
        APP_ERROR_CHECK(err_code);
    }
}



static uint8_t calculate_checksum(uint8_t *data, uint8_t length)
{
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < length; i++) {
        checksum ^= data[i]; 
    }
    return checksum;
}
static bool is_target_device(const ble_gap_evt_adv_report_t *p_adv_report)
{
    const uint8_t *p_data = p_adv_report->data.p_data;
    uint16_t data_len = p_adv_report->data.len;

    for (uint16_t i = 0; i < data_len - 1; i++)
    {
        if (p_data[i] == 0x49 && p_data[i + 1] == 0x54)
        {
            return true;
        }
    }
    return false;
}



static void start_scan(void)
{
    ret_code_t err_code;
    
    ble_gap_scan_params_t scan_params = m_scan.scan_params;
    scan_params.timeout = m_scan_duration / 10;
    err_code = nrf_ble_scan_params_set(&m_scan, &scan_params);
    APP_ERROR_CHECK(err_code);

    err_code = nrf_ble_scan_start(&m_scan);
    APP_ERROR_CHECK(err_code);

    ssd1305_write_command(0xAF); // Turn display back on
    ssd1305_clear_display();
    ssd1305_draw_string("Scanning started", 0, 2);

    char buffer[64];
    sprintf(buffer, "Scanning started for %d ms...\r\n", m_scan_duration);
    uart_print(buffer);
}

APP_TIMER_DEF(m_scan_timer);


static void scan_timer_handler(void * p_context)
{
    advertising_start();  // This is correct!
    app_timer_start(m_adv_timer, APP_TIMER_TICKS(m_adv_time), NULL);
}



static void adv_timer_handler(void * p_context)
{
    advertising_stop();
    start_scan();
}

static void scan_evt_handler(scan_evt_t const * p_scan_evt)
{
    switch(p_scan_evt->scan_evt_id)
    {
        case NRF_BLE_SCAN_EVT_SCAN_TIMEOUT:
        {
            uart_print("Scanning completed.\r\n");
            process_scanned_devices();
            enter_low_power_sleep_mode(); 
            break;
        }
        
        default:
            break;
    }
}

static void enter_low_power_sleep_mode(void)
{
    uart_print("Entering sleep mode...\r\n");

    nrf_ble_scan_stop();
    //app_uart_close(); this function unitializes all the uart peripherals once called
    app_timer_start(m_scan_timer, APP_TIMER_TICKS(m_sleep_time), NULL);
    ssd1305_clear_display();  // Clears before powering off
    ssd1305_write_command(0xAE);  // Display OFF

}
  
volatile bool adv_data_ready = false;

void process_scanned_devices()
{
    sort_devices_by_rssi();

    uint8_t display_count = (m_device_count < m_max_devices) ? m_device_count : m_max_devices;

    char line_buffer[256] = {0};
    char temp[32];

    for (uint8_t i = 0; i < display_count; i++)
    {
        sprintf(temp, "%02X:%02X %d ", 
                m_devices[i].addr[1], 
                m_devices[i].addr[0], 
                m_devices[i].rssi);
        strcat(line_buffer, temp);
    }

    uart_print(line_buffer);
    uart_print("\r\n");

    uint8_t checksum = calculate_checksum((uint8_t*)m_devices, display_count * sizeof(scanned_device_t));
    char buffer[64];
    sprintf(buffer, "Checksum: 0x%02X\r\n", checksum);
    uart_print(buffer);

    m_device_count = 0;
}



static void ble_evt_handler(ble_evt_t const * p_ble_evt, void * p_context)
{
    switch (p_ble_evt->header.evt_id)
    {
        case BLE_GAP_EVT_ADV_REPORT:
        {
            ble_gap_evt_adv_report_t const * p_adv_report = &p_ble_evt->evt.gap_evt.params.adv_report;

            if (!is_target_device(p_adv_report))
                return;

            if (p_adv_report->rssi >= m_rssi_threshold)
            {
                if (m_device_count < MAX_DEVICES_TO_SCAN)
                {
                    memcpy(m_devices[m_device_count].addr, p_adv_report->peer_addr.addr, 6);
                    m_devices[m_device_count].rssi = p_adv_report->rssi;
                    m_device_count++;
                }
            }
            break;
        }

        default:
            break;
    }
}



static void uart_event_handler(app_uart_evt_t * p_event);

static void uart_init(void)
{
    uint32_t err_code;
    app_uart_comm_params_t comm_params;
    

    comm_params.rx_pin_no    = RX_PIN_NUMBER;
    comm_params.tx_pin_no    = TX_PIN_NUMBER;
    comm_params.rts_pin_no   = RTS_PIN_NUMBER;
    comm_params.cts_pin_no   = CTS_PIN_NUMBER;
    comm_params.flow_control = APP_UART_FLOW_CONTROL_DISABLED;
    comm_params.use_parity   = false;
    comm_params.baud_rate    = NRF_UART_BAUDRATE_115200;
    
    APP_UART_FIFO_INIT(&comm_params,
                       256,
                       256,
                       uart_event_handler,
                       APP_IRQ_PRIORITY_LOWEST,
                       err_code);
    APP_ERROR_CHECK(err_code);
}

static void start_scan(void);
static void strip_spaces(char *str)
{
    char *src = str, *dst = str;
    while (*src)
    {
        if (*src != ' ')
            *dst++ = *src;
        src++;
    }
    *dst = '\0';
}
volatile bool uart_line_received = false;
static char uart_rx_line[64];
static uint8_t uart_rx_index = 0;


void process_uart_command(int value)
{
    char msg[64];

    switch (config_state)
    {
        case SCAN:
            m_max_devices = value;
            sprintf(msg, "\r\nSCAN set to: %d\r\n", m_max_devices);
            uart_print(msg);
            config_state = SLEEP;
            break;

        case SLEEP:
            m_sleep_time = value;
            sprintf(msg, "\r\nSLEEP set to: %d ms\r\n", m_sleep_time);
            uart_print(msg);
            config_state = ADV;
            break;

        case ADV:
            m_adv_time = value;
            sprintf(msg, "\r\nADV set to: %d ms\r\n", m_adv_time);
            uart_print(msg);
            config_state = SCANTIME;
            break;

        case SCANTIME:
            m_scan_duration = value;
            sprintf(msg, "\r\nSCANTIME set to: %d ms\r\n", m_scan_duration);
            uart_print(msg);
            config_state = RSSI;
            break;

        case RSSI:
            m_rssi_threshold = value;
            sprintf(msg, "\r\nRSSI threshold set to: %d dBm\r\n", m_rssi_threshold);
            uart_print(msg);
            config_state = COMPLETE;
            config_done = true;
            break;

        default:
            break;
    }

    if (!config_done)
    {
        prompt_next_config();
    }
    else
    {
        uart_print("\r\nConfiguration complete. Starting scan...\r\n");
        nrf_delay_ms(500);
        start_scan();
    }
}


static void uart_event_handler(app_uart_evt_t * p_event)
{
    switch (p_event->evt_type)
    {
        case APP_UART_DATA_READY:
        {
            uint8_t byte;
            if (app_uart_get(&byte) != NRF_SUCCESS)
                return;

            app_uart_put(byte);  

            if (byte == '\n' || byte == '\r')
            {
                if (uart_rx_index > 0)
                {
                    uart_rx_line[uart_rx_index] = '\0';  
                    uart_line_received = true;
                }
                uart_rx_index = 0;
            }
            else if (uart_rx_index < sizeof(uart_rx_line) - 1)
            {
                uart_rx_line[uart_rx_index++] = byte;
            }
            break;
        }
        default:
            break;
    }
}

static void scan_init(void)
{
    ret_code_t err_code;
    nrf_ble_scan_init_t init_scan;
    
    memset(&init_scan, 0, sizeof(init_scan));
    
    init_scan.connect_if_match = false; 
    init_scan.conn_cfg_tag     = APP_BLE_CONN_CFG_TAG;
    
    err_code = nrf_ble_scan_init(&m_scan, &init_scan, scan_evt_handler);
    APP_ERROR_CHECK(err_code);
    
    nrf_ble_scan_params_set(&m_scan, NULL);
}




int main(void)
{
    ret_code_t err_code;


    twi_init();
    ssd1305_init();
    ssd1305_clear_display();

    err_code = app_timer_init();
    APP_ERROR_CHECK(err_code);
    
    err_code = app_timer_create(&m_scan_timer, APP_TIMER_MODE_SINGLE_SHOT, scan_timer_handler);
    APP_ERROR_CHECK(err_code);

    err_code = app_timer_create(&m_adv_timer, APP_TIMER_MODE_SINGLE_SHOT, adv_timer_handler);
    APP_ERROR_CHECK(err_code);

    err_code = nrf_pwr_mgmt_init();
    APP_ERROR_CHECK(err_code);

    uart_init();
    
    nrf_gpio_cfg_input(13,NRF_GPIO_PIN_PULLUP);
    err_code = nrf_sdh_enable_request();
    APP_ERROR_CHECK(err_code);

    uint32_t ram_start = 0;
    err_code = nrf_sdh_ble_default_cfg_set(APP_BLE_CONN_CFG_TAG, &ram_start);
    APP_ERROR_CHECK(err_code);

    err_code = nrf_sdh_ble_enable(&ram_start);
    APP_ERROR_CHECK(err_code);

    ble_gap_conn_sec_mode_t sec_mode;
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&sec_mode);

    err_code = sd_ble_gap_device_name_set(&sec_mode, 
                (const uint8_t *)"Pratham",
                strlen("Pratham"));
    APP_ERROR_CHECK(err_code);
    sd_power_dcdc_mode_set(NRF_POWER_DCDC_ENABLE);

    NRF_SDH_BLE_OBSERVER(m_ble_observer, APP_BLE_OBSERVER_PRIO, ble_evt_handler, NULL);

    scan_init();
    advertising_init();


    uart_print("System ready. Begin configuration...\r\n");
    prompt_next_config();

    while (true)
{
    nrf_pwr_mgmt_run(); 
    
    if (uart_line_received)
    {
        uart_line_received = false;

        int value = atoi(uart_rx_line);
        process_uart_command(value);
    }

    if (adv_data_ready)
    {
        adv_data_ready = false;

        process_scanned_devices();
    }
    if (!nrf_gpio_pin_read(13))
{
    uart_print("\r\nButton press resetting system...\r\n");

    nrf_ble_scan_stop(); 
    advertising_stop(); 

    app_timer_stop(m_scan_timer);
    app_timer_stop(m_adv_timer);

    m_device_count = 0;
    config_state = SCAN;
    config_done = false;

    prompt_next_config();

    nrf_delay_ms(500);
    while (nrf_gpio_pin_read(13));
    nrf_delay_ms(200);
}
}
}