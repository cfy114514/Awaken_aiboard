#include "wifi_board.h"
#include "audio_codecs/vb6824_audio_codec.h"
#include "system_reset.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "iot/thing_manager.h"
#include "led/single_led.h"
#include "power_save_timer.h"

#include <wifi_station.h>
#include <esp_log.h>
#include <esp_timer.h>
#include "mcp_server.h"
#include "assets/lang_config.h"
#include <ssid_manager.h>

// 当禁用LCD时，不包含显示相关头文件
#ifndef CONFIG_AWAKEN_AIBOARD_DISABLE_LCD
#include "display/lcd_display.h"
#include <driver/i2c_master.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <driver/spi_common.h>
#include <esp_lcd_gc9a01.h>
#if CONFIG_USE_EYE_STYLE_ES8311
#include "touch_button.h"
#endif
#endif

#define TAG "AwakenAiboard"

class AwakenAiboard : public WifiBoard
{
private:
    Button boot_button_;
    VbAduioCodec audio_codec;
    PowerSaveTimer *power_save_timer_;
    int64_t boot_time_us_; // 开机时间（微秒），用于按钮保护期
    bool first_idle_auto_wake_done_ = false; // 标记是否已经完成首次自动唤醒

    // 首次进入idle状态时自动唤醒智能体
    void CheckFirstIdleAutoWake()
    {
        if (!first_idle_auto_wake_done_) {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateIdle) {
                first_idle_auto_wake_done_ = true;
                ESP_LOGI(TAG, "首次进入idle状态，自动唤醒智能体");
                
                // 延迟2秒后自动唤醒，确保系统完全稳定
                
                
                // 获取智能体人格信息
                app.Schedule([this]() {
                    vTaskDelay(pdMS_TO_TICKS(1500)); // 延迟1.5秒确保唤醒完成
                    ESP_LOGI(TAG, "执行数据查询: get_kalach_persona");
                    Application::GetInstance().WakeWordInvoke("你好，现在请执行查询数据: get_kalach_persona，并且从现在开始扮演这个角色");
                    // data-query__get_kalach_persona
                });
                
            }
        }
    }

    void InitializePowerSaveTimer()
    {
        power_save_timer_ = new PowerSaveTimer(-1, 60, 300);
        power_save_timer_->OnEnterSleepMode([this]()
                                            {
                                                ESP_LOGI(TAG, "Enabling sleep mode");
                                                // gpio_set_level(SLEEP_GOIO, 0);
                                            });
        power_save_timer_->OnExitSleepMode([this]()
                                           {
                                               ESP_LOGI(TAG, "Exiting sleep mode");
                                               // gpio_set_level(SLEEP_GOIO, 1);
                                           });
        power_save_timer_->OnShutdownRequest([this]()
                                             {
                                                 // pmic_->PowerOff();
                                                 // gpio_set_level(SLEEP_GOIO, 0);
                                                 //  ESP_LOGI(TAG,"Not used for a long time. Shut down. Press and hold to turn on!");
                                                 //  gpio_set_level(SLEEP_GOIO, 0);
                                             });
        power_save_timer_->SetEnabled(true);
    }

    // 初始化按钮
    void InitializeButtons()
    {
        // 当boot_button_被点击时，执行以下操作
        boot_button_.OnClick([this]()
                             {
            // 检查是否在开机保护期内（5秒）
            int64_t current_time = esp_timer_get_time();
            if (current_time - boot_time_us_ < 5000000) { // 5秒 = 5,000,000微秒
                ESP_LOGI(TAG, "按钮保护期内，忽略点击事件");
                return;
            }
            
            // 获取应用程序实例
            auto& app = Application::GetInstance();
            // 如果设备状态为kDeviceStateStarting且WifiStation未连接，则重置Wifi配置
            if (app.GetDeviceState() == kDeviceStateStarting && !WifiStation::GetInstance().IsConnected()) {
                ResetWifiConfiguration();
            }
            // 切换聊天状态
            app.ToggleChatState(); });

        boot_button_.OnPressRepeat([this](uint16_t count)
                                   {
            if(count >= 3){
                ESP_LOGI(TAG, "重新配网");
                ResetWifiConfiguration();
            } });
#if (defined(CONFIG_VB6824_OTA_SUPPORT) && CONFIG_VB6824_OTA_SUPPORT == 1)
        boot_button_.OnDoubleClick([this]()
                                   {
            if (esp_timer_get_time() > 20 * 1000 * 1000) {
                ESP_LOGI(TAG, "Long press, do not enter OTA mode %ld", (uint32_t)esp_timer_get_time());
                return;
            }
            audio_codec.OtaStart(0); });
#endif
        // boot_button_.OnDoubleClick([this]() {
        //     auto& app = Application::GetInstance();
        //     app.eye_style_num = (app.eye_style_num+1) % 8;
        //     app.eye_style(app.eye_style_num);
        // });
    }

    // 物联网初始化，添加对 AI 可见设备
    void InitializeIot()
    {
        auto &thing_manager = iot::ThingManager::GetInstance();
        thing_manager.AddThing(iot::CreateThing("Speaker"));
        // 移除屏幕设备，因为没有LCD显示
        // thing_manager.AddThing(iot::CreateThing("Screen"));
        // thing_manager.AddThing(iot::CreateThing("Lamp"));
    }

    virtual void StartNetwork() override
    {

        // User can press BOOT button while starting to enter WiFi configuration mode
        if (wifi_config_mode_)
        {
            EnterWifiConfigMode();
            return;
        }

        // If no WiFi SSID is configured, enter WiFi configuration mode
        auto &ssid_manager = SsidManager::GetInstance();
        auto ssid_list = ssid_manager.GetSsidList();
        if (ssid_list.empty())
        {
            wifi_config_mode_ = true;
            EnterWifiConfigMode();
            return;
        }

        auto &wifi_station = WifiStation::GetInstance();
        wifi_station.OnScanBegin([this]()
                                 {
        ESP_LOGI(TAG, "WiFi扫描开始"); });
        wifi_station.OnConnect([this](const std::string &ssid)
                               {
        ESP_LOGI(TAG, "正在连接到 %s...", ssid.c_str()); });
        wifi_station.OnConnected([this](const std::string &ssid)
                                 {
        ESP_LOGI(TAG, "已连接到 %s", ssid.c_str()); });
        wifi_station.Start();

        // Try to connect to WiFi, if failed, launch the WiFi configuration AP
        if (!wifi_station.WaitForConnected(60 * 1000))
        {
            wifi_station.Stop();
            wifi_config_mode_ = true;
            EnterWifiConfigMode();
            return;
        }
    }

public:
    AwakenAiboard() : boot_button_(BOOT_BUTTON_GPIO), audio_codec(CODEC_RX_GPIO, CODEC_TX_GPIO)
    {
        // 记录开机时间
        boot_time_us_ = esp_timer_get_time();
        ESP_LOGI(TAG, "开机时间记录: %lld微秒", boot_time_us_);

        // 初始化按钮
        InitializeButtons();
        // 初始化物联网
        InitializeIot();

        // 设置SLEEP_GOIO引脚为上拉输入模式
        gpio_set_pull_mode(SLEEP_GOIO, GPIO_PULLUP_ONLY);
        // 设置SLEEP_GOIO引脚为输出模式
        gpio_set_direction(SLEEP_GOIO, GPIO_MODE_OUTPUT);
        // 设置SLEEP_GOIO引脚电平为高
        gpio_set_level(SLEEP_GOIO, 1);

        // 初始化省电定时器
        InitializePowerSaveTimer();

        // 设置音频编解码器唤醒回调函数
        audio_codec.OnWakeUp([this](const std::string &command)
                             {
            // 如果唤醒词为vb6824_get_wakeup_word()，则唤醒设备
            if (command == std::string(vb6824_get_wakeup_word())){
                if(Application::GetInstance().GetDeviceState() != kDeviceStateListening){
                    Application::GetInstance().WakeWordInvoke("你好");
                }
            // 如果唤醒词为"开始配网"，则重置WiFi配置
            }else if (command == "开始配网"){
                ResetWifiConfiguration();
            } });
        audio_codec.SetOutputVolume(100);
        
        // 启动定时检查任务，监控设备状态变化以实现首次自动唤醒
        xTaskCreate([](void* param) {
            auto* self = static_cast<AwakenAiboard*>(param);
            while (true) {
                self->CheckFirstIdleAutoWake();
                vTaskDelay(pdMS_TO_TICKS(1000)); // 每秒检查一次
                
                // 如果已经完成首次自动唤醒，退出任务
                if (self->first_idle_auto_wake_done_) {
                    break;
                }
            }
            vTaskDelete(NULL);
        }, "auto_wake_monitor", 2048, this, 1, NULL);
    }

    virtual Led *GetLed() override
    {
        static SingleLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    virtual AudioCodec *GetAudioCodec() override
    {
        return &audio_codec;
    }

    virtual Display *GetDisplay() override
    {
        return nullptr; // 无显示屏
    }
};

DECLARE_BOARD(AwakenAiboard);
