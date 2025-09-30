/**
 * @file main.c
 * @brief ESP32 LED Blink and Serial Print Example (ESP-IDF)
 *
 * This example demonstrates multitasking on the ESP32 using FreeRTOS.
 * It blinks an external LED connected to a GPIO pin and prints a message
 * to the serial monitor at different intervals using separate tasks.
 *
 * Hardware setup:
 * - Connect an LED (with a suitable current-limiting resistor) between GPIO2 and GND.
 * - Update BLINK_GPIO if you use a different pin.
 *
 * Note:
 * - The ESP32-WROOM-32D module and the development board do not have an onboard LED.
 * - This example assumes an external LED is connected to GPIO2.
 *
 * @author Lim Kai Zhe
 * @date 2025-09-10
 */

// Standard headers
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"


#include "esp_http_client.h"
#include "cJSON.h"
#include "freertos/event_groups.h"
#include "esp_tls.h"
#include "esp_tls_crypto.h"

#include "esp_wn_iface.h"

// WiFi configuration 
#define WIFI_SSID      "Eco"      
#define WIFI_PASS      "p@$$word"  
#define WIFI_MAX_RETRY 10

static const char *TAG = "wifi_station";

static int s_retry_num = 0;

static const char *QWEN_ROOT_CA =
"-----BEGIN CERTIFICATE-----\n"
"MIIEmDCCA4CgAwIBAgIRAIHlq5jkbzW5HC/6F4cYyFowDQYJKoZIhvcNAQELBQAw\n"
"TDEgMB4GA1UECxMXR2xvYmFsU2lnbiBSb290IENBIC0gUjMxEzARBgNVBAoTCkds\n"
"b2JhbFNpZ24xEzARBgNVBAMTCkdsb2JhbFNpZ24wHhcNMjQwOTE4MDMxNDM4WhcN\n"
"MjkwMzE4MDAwMDAwWjBTMQswCQYDVQQGEwJCRTEZMBcGA1UEChMQR2xvYmFsU2ln\n"
"biBudi1zYTEpMCcGA1UEAxMgR2xvYmFsU2lnbiBHQ0MgUjMgT1YgVExTIENBIDIw\n"
"MjQwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQC5lrgAUqYgYP+N2gEP\n"
"Qj5OjJRX3nBisPkBYuzNql3pnu8FFO88rqziWiwNt3kR+10s8cLetPbdaV17Mgzp\n"
"NCRcb0C3/dAYK0ZyRSS//474Jd13BP5U5F3mqUP5HOasweN0JQ5nZ1IDlELVWhRI\n"
"3+teJr3H9X3HAGVvRDqYAGVTxuM9cR3ppuaYSroAb4A+RaDhDiGgcYHupeapDi+M\n"
"0swhhhPoz8MU/FEATldM+1pLNjCp02tsbmxC4c9UbCGU6MZU3YoFFPRA81VUp1h2\n"
"HkzMvDfKsPL6KaNDvxRXgi6QLBKz9CqKUhgn1y6QGZqFcliXY2n+goAgZYhqMDI4\n"
"l4+TAgMBAAGjggFsMIIBaDAOBgNVHQ8BAf8EBAMCAYYwHQYDVR0lBBYwFAYIKwYB\n"
"BQUHAwEGCCsGAQUFBwMCMBIGA1UdEwEB/wQIMAYBAf8CAQAwHQYDVR0OBBYEFNrT\n"
"qAhIDDQ3WO7lp3UuWfzW3Dw4MB8GA1UdIwQYMBaAFI/wS3+oLkUkrk1Q+mOai97i\n"
"3Ru8MHsGCCsGAQUFBwEBBG8wbTAuBggrBgEFBQcwAYYiaHR0cDovL29jc3AyLmds\n"
"b2JhbHNpZ24uY29tL3Jvb3RyMzA7BggrBgEFBQcwAoYvaHR0cDovL3NlY3VyZS5n\n"
"bG9iYWxzaWduLmNvbS9jYWNlcnQvcm9vdC1yMy5jcnQwNgYDVR0fBC8wLTAroCmg\n"
"J4YlaHR0cDovL2NybC5nbG9iYWxzaWduLmNvbS9yb290LXIzLmNybDAuBgNVHSAE\n"
"JzAlMAgGBmeBDAECAjAMBgorBgEEAaAyCgECMAsGCSsGAQQBoDIBFDANBgkqhkiG\n"
"9w0BAQsFAAOCAQEAWQGrUUCJ1WrivLJDNIPW6ce8c2r1i/oDBMxM9X9j+TnC6rsr\n"
"9arP6jWpZ5nMoS9z3Q91egNUd3akxoVbzcKQqEllDz+tn3IVK8e7hW4DIzC4bO7u\n"
"r56Gyojn8+7zYS3FpenY57CVo4ihBsnTNSy+DURBbKTKFPwmoUcLsP4ry2kbFjI6\n"
"YVgm9JcvCgaVYgVzDBZtmJrAd2kaudQ/KXHD63kuP/RrFiMhr1FJnjWD1A79TbPw\n"
"WKnNzqBRl/ONB4xWb3LEV/nRjGN34By/UyGLnRi3qSA38j/oG25a+pUCBw1hH+Qe\n"
"JI6wy6Il7Dat8NzQpJmYLGcaiSTY3TZl51f4xw==\n"
"-----END CERTIFICATE-----\n";

// Event group to signal when WiFi is connected
static EventGroupHandle_t wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0


// Qwen/OpenAI API configuration
#define QWEN_API_ENDPOINT "https://dashscope-intl.aliyuncs.com/compatible-mode/v1/chat/completions" /**< Qwen/OpenAI endpoint URL */
#define QWEN_API_KEY      "Bearer sk-a6cd551e71f1472ab3ff3532c43f677a"  /**< Qwen/OpenAI API key (use 'Bearer ' prefix) */
#define QWEN_MODEL        "qwen-flash"          /**< Qwen model name */

// Example user query (replace or set dynamically as needed)
#define QWEN_USER_QUERY   "What is the capital of France?"

/**
 * @brief Task to send a query to the Qwen/OpenAI endpoint and print the response.
 *
 * @param pvParameters Not used.
 */
void qwen_query_task(void *pvParameters)
{
    // Prepare JSON request body
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "model", QWEN_MODEL);
    cJSON *messages = cJSON_CreateArray();
    cJSON *user_msg = cJSON_CreateObject();
    cJSON_AddStringToObject(user_msg, "role", "user");
    cJSON_AddStringToObject(user_msg, "content", QWEN_USER_QUERY);
    cJSON_AddItemToArray(messages, user_msg);
    cJSON_AddItemToObject(root, "messages", messages);
    char *post_data = cJSON_PrintUnformatted(root);
    esp_http_client_config_t config = {
        .url = QWEN_API_ENDPOINT,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000,
        .host = "dashscope-intl.aliyuncs.com", // Ensure SNI is set
        .cert_pem = QWEN_ROOT_CA,
        .skip_cert_common_name_check = true,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);

    // Set HTTP headers
    esp_http_client_set_header(client, "Authorization", QWEN_API_KEY);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Connection", "close");
    esp_http_client_set_header(client, "Upgrade", "");

    // Set POST body
    esp_http_client_set_post_field(client, post_data, strlen(post_data));

    // Perform the request
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        printf("Qwen API HTTP Status: %d\n", status);
        int content_length = esp_http_client_get_content_length(client);
        printf("Content length: %d\n", content_length);

        // Read response in a loop
        char buffer[4096];
        int total_read = 0;
        int read_len = 0;
        do {
            read_len = esp_http_client_read(client, buffer + total_read, sizeof(buffer) - 1 - total_read);
            if (read_len > 0) {
                total_read += read_len;
            }
        } while (read_len > 0 && total_read < (int)(sizeof(buffer) - 1));
        buffer[total_read] = '\0';

        if (total_read > 0) {
            printf("Qwen API raw response (%d bytes):\n%s\n", total_read, buffer);
            // Parse and print only the assistant's reply
            cJSON *resp_json = cJSON_Parse(buffer);
            if (resp_json) {
                cJSON *choices = cJSON_GetObjectItem(resp_json, "choices");
                if (choices && cJSON_IsArray(choices)) {
                    cJSON *first_choice = cJSON_GetArrayItem(choices, 0);
                    if (first_choice) {
                        cJSON *message = cJSON_GetObjectItem(first_choice, "message");
                        if (message) {
                            cJSON *content = cJSON_GetObjectItem(message, "content");
                            if (content && cJSON_IsString(content)) {
                                printf("Assistant: %s\n", content->valuestring);
                            }
                        }
                    }
                }
                cJSON_Delete(resp_json);
            } else {
                printf("Qwen API response: %s\n", buffer);
            }
        } else {
            printf("No response body received from Qwen API.\n");
            printf("Qwen API raw response (0 bytes):\n%s\n", buffer);
        }
    } else {
        printf("HTTP POST request to Qwen API failed: %s\n", esp_err_to_name(err));
    }

    // Clean up
    esp_http_client_cleanup(client);
    cJSON_Delete(root);
    free(post_data);

    // Delete this task when done
    vTaskDelete(NULL);
}

/**
 * @brief Event handler for WiFi events
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "Retrying to connect to the AP");
        } else {
            ESP_LOGI(TAG, "Connect to the AP fail");
        }
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP: %s", ip4addr_ntoa(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

/**
 * @brief Initialize WiFi as a station and connect
 */
void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_sta finished.");
    ESP_LOGI(TAG, "connect to ap SSID:%s password:%s", WIFI_SSID, WIFI_PASS);
}


#define BLINK_GPIO GPIO_NUM_2  /**< GPIO pin for external LED */
#define BLINK_ON_TIME_MS 1000  /**< LED ON duration in milliseconds */
#define BLINK_OFF_TIME_MS 2000 /**< LED OFF duration in milliseconds */
#define SERIAL_PRINT_INTERVAL_MS 10000 /**< Serial print interval in milliseconds */

/**
 * @brief Task to blink an external LED at a 3-second interval (1s ON, 2s OFF).
 *
 * @param pvParameters Not used.
 */
void led_blink_task(void *pvParameters)
{
    // Configure the GPIO pin for output
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BLINK_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    while (1) {
        // Turn the LED on
        gpio_set_level(BLINK_GPIO, 1);
        vTaskDelay(pdMS_TO_TICKS(BLINK_ON_TIME_MS));

        // Turn the LED off
        gpio_set_level(BLINK_GPIO, 0);
        vTaskDelay(pdMS_TO_TICKS(BLINK_OFF_TIME_MS));
    }
}

/**
 * @brief Task to print a message to the serial monitor every 10 seconds.
 *
 * @param pvParameters Not used.
 */
void serial_print_task(void *pvParameters)
{
    while (1) {
        printf("Hello from ESP32! This message prints every 10 seconds.\n");
        vTaskDelay(pdMS_TO_TICKS(SERIAL_PRINT_INTERVAL_MS));
    }
}

/**
 * @brief Main application entry point.
 *
 * Creates two FreeRTOS tasks:
 * - One for blinking the LED.
 * - One for printing to the serial monitor.
 */
void app_main(void)
{
    // Initialize NVS (required for WiFi)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Create the event group for WiFi connection
    wifi_event_group = xEventGroupCreate();

    // Initialize and connect to WiFi
    wifi_init_sta();

    // Create the LED blink task with default priority
    xTaskCreate(
        led_blink_task,      // Task function
        "LED_Blink_Task",    // Name of the task
        2048,                // Stack size in words
        NULL,                // Task input parameter
        5,                   // Priority
        NULL                 // Task handle
    );

    // Create the serial print task with default priority
    xTaskCreate(
        serial_print_task,   // Task function
        "Serial_Print_Task", // Name of the task
        2048,                // Stack size in words
        NULL,                // Task input parameter
        5,                   // Priority
        NULL                 // Task handle
    );

    // Wait for WiFi to connect before starting Qwen query task
    xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    xTaskCreate(
        qwen_query_task,     // Task function
        "Qwen_Query_Task",  // Name of the task
        8192,                // Stack size in words (increase if needed)
        NULL,                // Task input parameter
        5,                   // Priority
        NULL                 // Task handle
    );
}

