#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/adc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/usb/cdc.h>
#include <libopencm3/usb/usbd.h>

static volatile uint32_t g_uptime_ms = 0;
static bool g_usb_configured = false;

void sys_tick_handler(void) {
    g_uptime_ms++;
}

static const struct usb_device_descriptor dev_descr = {
    .bLength = USB_DT_DEVICE_SIZE,
    .bDescriptorType = USB_DT_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = USB_CLASS_CDC,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = 64,
    .idVendor = 0x0483,  /* STMicroelectronics */
    .idProduct = 0x5740, /* Virtual COM Port */
    .bcdDevice = 0x0200,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

static const struct usb_endpoint_descriptor comm_endp[] = {{
    .bLength = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType = USB_DT_ENDPOINT,
    .bEndpointAddress = 0x83,
    .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
    .wMaxPacketSize = 16,
    .bInterval = 255,
}};

static const struct usb_endpoint_descriptor data_endp[] = {
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress = 0x01,
        .bmAttributes = USB_ENDPOINT_ATTR_BULK,
        .wMaxPacketSize = 64,
        .bInterval = 1,
    },
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress = 0x82,
        .bmAttributes = USB_ENDPOINT_ATTR_BULK,
        .wMaxPacketSize = 64,
        .bInterval = 1,
    },
};

static const struct {
    struct usb_cdc_header_descriptor header;
    struct usb_cdc_call_management_descriptor call_mgmt;
    struct usb_cdc_acm_descriptor acm;
    struct usb_cdc_union_descriptor cdc_union;
} __attribute__((packed)) cdcacm_functional_descriptors = {
    .header = {
        .bFunctionLength = sizeof(struct usb_cdc_header_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_HEADER,
        .bcdCDC = 0x0110,
    },
    .call_mgmt = {
        .bFunctionLength = sizeof(struct usb_cdc_call_management_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_CALL_MANAGEMENT,
        .bmCapabilities = 0,
        .bDataInterface = 1,
    },
    .acm = {
        .bFunctionLength = sizeof(struct usb_cdc_acm_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_ACM,
        .bmCapabilities = 0,
    },
    .cdc_union = {
        .bFunctionLength = sizeof(struct usb_cdc_union_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_UNION,
        .bControlInterface = 0,
        .bSubordinateInterface0 = 1,
    },
};

static const struct usb_interface_descriptor comm_iface[] = {{
    .bLength = USB_DT_INTERFACE_SIZE,
    .bDescriptorType = USB_DT_INTERFACE,
    .bInterfaceNumber = 0,
    .bAlternateSetting = 0,
    .bNumEndpoints = 1,
    .bInterfaceClass = USB_CLASS_CDC,
    .bInterfaceSubClass = USB_CDC_SUBCLASS_ACM,
    .bInterfaceProtocol = USB_CDC_PROTOCOL_AT,
    .iInterface = 0,
    .endpoint = comm_endp,
    .extra = &cdcacm_functional_descriptors,
    .extralen = sizeof(cdcacm_functional_descriptors),
}};

static const struct usb_interface_descriptor data_iface[] = {{
    .bLength = USB_DT_INTERFACE_SIZE,
    .bDescriptorType = USB_DT_INTERFACE,
    .bInterfaceNumber = 1,
    .bAlternateSetting = 0,
    .bNumEndpoints = 2,
    .bInterfaceClass = USB_CLASS_DATA,
    .bInterfaceSubClass = 0,
    .bInterfaceProtocol = 0,
    .iInterface = 0,
    .endpoint = data_endp,
}};

static const struct usb_interface ifaces[] = {
    {.num_altsetting = 1, .altsetting = comm_iface},
    {.num_altsetting = 1, .altsetting = data_iface},
};

static const struct usb_config_descriptor config = {
    .bLength = USB_DT_CONFIGURATION_SIZE,
    .bDescriptorType = USB_DT_CONFIGURATION,
    .wTotalLength = 0,
    .bNumInterfaces = 2,
    .bConfigurationValue = 1,
    .iConfiguration = 0,
    .bmAttributes = 0x80,
    .bMaxPower = 0x32,
    .interface = ifaces,
};

static const char *usb_strings[] = {
    "STM32 Lab4",
    "STM32F103 Temperature Sensor",
    "0001",
};

static uint8_t usbd_control_buffer[128];

static enum usbd_request_return_codes cdcacm_control_request(
    usbd_device *usbd_dev,
    struct usb_setup_data *req,
    uint8_t **buf,
    uint16_t *len,
    void (**complete)(usbd_device *usbd_dev, struct usb_setup_data *req)
) {
    (void)usbd_dev;
    (void)buf;
    (void)complete;

    switch (req->bRequest) {
        case USB_CDC_REQ_SET_CONTROL_LINE_STATE:
            return USBD_REQ_HANDLED;
        case USB_CDC_REQ_SET_LINE_CODING:
            if (*len < sizeof(struct usb_cdc_line_coding)) {
                return USBD_REQ_NOTSUPP;
            }
            return USBD_REQ_HANDLED;
    }
    return USBD_REQ_NOTSUPP;
}

static void cdcacm_set_config(usbd_device *usbd_dev, uint16_t wValue) {
    (void)wValue;
    usbd_ep_setup(usbd_dev, 0x01, USB_ENDPOINT_ATTR_BULK, 64, NULL);
    usbd_ep_setup(usbd_dev, 0x82, USB_ENDPOINT_ATTR_BULK, 64, NULL);
    usbd_ep_setup(usbd_dev, 0x83, USB_ENDPOINT_ATTR_INTERRUPT, 16, NULL);
    usbd_register_control_callback(
        usbd_dev,
        USB_REQ_TYPE_CLASS | USB_REQ_TYPE_INTERFACE,
        USB_REQ_TYPE_TYPE | USB_REQ_TYPE_RECIPIENT,
        cdcacm_control_request
    );
    g_usb_configured = true;
}


static void clock_and_systick_init(void) {
    rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);

    systick_set_clocksource(STK_CSR_CLKSOURCE_AHB);
    systick_set_reload(72000 - 1);
    systick_interrupt_enable();
    systick_counter_enable();
}

static void led_init(void) {
    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_set_mode(GPIOC, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO13);
    gpio_set(GPIOC, GPIO13);
}

static void usb_reset_pulse(void) {
    rcc_periph_clock_enable(RCC_GPIOA);
    gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO12);
    gpio_clear(GPIOA, GPIO12);
    for (volatile uint32_t i = 0; i < 800000; i++) {
        __asm__("nop");
    }
}

static void temp_adc_init(void) {
    rcc_periph_clock_enable(RCC_ADC1);
    rcc_set_adcpre(RCC_CFGR_ADCPRE_PCLK2_DIV6); /* 72 МГц / 6 = 12 МГц */

    adc_power_off(ADC1);
    adc_disable_scan_mode(ADC1);
    adc_set_single_conversion_mode(ADC1);
    adc_disable_external_trigger_regular(ADC1);
    adc_set_right_aligned(ADC1);

    adc_set_sample_time(ADC1, ADC_CHANNEL_TEMP, ADC_SMPR_SMP_239DOT5CYC);
    adc_set_sample_time(ADC1, ADC_CHANNEL_VREF, ADC_SMPR_SMP_239DOT5CYC);

    adc_power_on(ADC1);
    for (volatile uint32_t i = 0; i < 10000; i++) {
        __asm__("nop");
    }

    adc_reset_calibration(ADC1);
    adc_calibrate(ADC1);

    adc_enable_temperature_sensor();
    for (volatile uint32_t i = 0; i < 10000; i++) {
        __asm__("nop");
    }
}

static uint16_t adc_read_channel(uint8_t channel) {
    uint8_t channel_array[1] = {channel};
    adc_set_regular_sequence(ADC1, 1, channel_array);
    adc_start_conversion_direct(ADC1);
    while (!adc_eoc(ADC1)) { }
    
    (void)adc_read_regular(ADC1);
    adc_start_conversion_direct(ADC1);
    while (!adc_eoc(ADC1)) { }
    
    return adc_read_regular(ADC1);
}

int main(void) {
    clock_and_systick_init();
    led_init();
    usb_reset_pulse();
    temp_adc_init();

    usbd_device *usbd_dev = usbd_init(
        &st_usbfs_v1_usb_driver,
        &dev_descr,
        &config,
        usb_strings,
        3,
        usbd_control_buffer,
        sizeof(usbd_control_buffer)
    );
    usbd_register_set_config_callback(usbd_dev, cdcacm_set_config);

    uint32_t last_sample_ms = 0;
    uint32_t last_send_ms = 0;
    uint32_t temp_sum = 0;
    uint32_t vref_sum = 0;
    uint32_t sample_count = 0;
    char tx_buf[32];

    while (1) {
        usbd_poll(usbd_dev);

        uint32_t now = g_uptime_ms;

        if (now - last_sample_ms >= 10) {
            last_sample_ms = now;
            temp_sum += adc_read_channel(ADC_CHANNEL_TEMP);
            vref_sum += adc_read_channel(ADC_CHANNEL_VREF);
            sample_count++;
        }

        if (now - last_send_ms >= 1000) {
            last_send_ms = now;
            gpio_toggle(GPIOC, GPIO13);

            if (g_usb_configured && sample_count > 0 && vref_sum > 0) {
                /* V_refint = 1.20 В = 120000 (в единицах по 10 мкВ) */
                int32_t v_sense_10uv = (int32_t)(((uint64_t)temp_sum * 120000ULL) / vref_sum);
                /* T * 100 = (1430.00 мВ - V_sense) / 4.3 мВ/°C + 25.00 °C */
                int32_t t100 = ((143000 - v_sense_10uv) * 10) / 43 + 2500;
                int32_t abs_t100 = (t100 < 0) ? -t100 : t100;

                int len = snprintf(
                    tx_buf,
                    sizeof(tx_buf),
                    "%s%ld.%02ld\r\n",
                    (t100 < 0) ? "-" : "+",
                    (long)(abs_t100 / 100),
                    (long)(abs_t100 % 100)
                );
                if (len > 0) {
                    usbd_ep_write_packet(usbd_dev, 0x82, tx_buf, (uint16_t)len);
                }
            }

            temp_sum = 0;
            vref_sum = 0;
            sample_count = 0;
        }
    }
}