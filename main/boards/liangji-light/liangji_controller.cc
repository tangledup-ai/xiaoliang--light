/*
    Liangji灯光控制器 - 基于CircularStrip(RMT驱动)
*/

#include <esp_log.h>

#include "application.h"
#include "board.h"
#include "config.h"
#include "led/circular_strip.h"
#include "led_strip_controller.h"
#include "liangji_light.h"
#include "mcp_server.h"
#include "power_manager.h"
#include <wifi_manager.h>

#define TAG "LiangjiController"

class LiangjiController {
private:
    CircularStrip* led_strip_;
    LedStripController* led_controller_;

public:
    LiangjiController(const HardwareConfig& hw_config, CircularStrip* led_strip)
        : led_strip_(led_strip) {
        ESP_LOGI(TAG, "Liangji控制器初始化（LED灯带 RMT驱动）");

        // 初始化LED灯带MCP工具控制器
        led_controller_ = new LedStripController(led_strip);

        RegisterMcpTools();
    }

    void RegisterMcpTools() {
        auto& mcp_server = McpServer::GetInstance();

        ESP_LOGI(TAG, "开始注册MCP工具...");

        // 动作工具 - 已禁用，返回提示信息
        mcp_server.AddTool("self.liangji.action",
                           "执行机器人动作（已禁用）。此设备未配置舵机，所有动作命令将被忽略。",
                           PropertyList({
                               Property("action", kPropertyTypeString, "none"),
                               Property("steps", kPropertyTypeInteger, 3, 1, 100),
                               Property("speed", kPropertyTypeInteger, 700, 100, 3000),
                               Property("direction", kPropertyTypeInteger, 1, -1, 1),
                               Property("amount", kPropertyTypeInteger, 30, 0, 170),
                               Property("arm_swing", kPropertyTypeInteger, 50, 0, 170)
                           }),
                           [this](const PropertyList& properties) -> ReturnValue {
                               ESP_LOGW(TAG, "收到动作命令，但舵机控制已禁用");
                               return "提示：此设备未配置舵机，动作命令被忽略";
                           });

        // 舵机序列工具 - 已禁用
        mcp_server.AddTool(
            "self.liangji.servo_sequences",
            "AI自定义动作编程（已禁用）。此设备未配置舵机，所有序列命令将被忽略。",
            PropertyList({Property("sequence", kPropertyTypeString, "{}")}),
            [this](const PropertyList& properties) -> ReturnValue {
                ESP_LOGW(TAG, "收到舵机序列命令，但舵机控制已禁用");
                return "提示：此设备未配置舵机，序列命令被忽略";
            });

        // 停止动作 - 已禁用
        mcp_server.AddTool("self.liangji.stop", "立即停止所有动作（已禁用）", PropertyList(),
                           [this](const PropertyList& properties) -> ReturnValue {
                               ESP_LOGW(TAG, "收到停止命令，但舵机控制已禁用");
                               return "提示：此设备未配置舵机";
                           });

        // 设置微调 - 已禁用
        mcp_server.AddTool(
            "self.liangji.set_trim",
            "校准单个舵机位置（已禁用）。此设备未配置舵机。",
            PropertyList({Property("servo_type", kPropertyTypeString, "left_leg"),
                          Property("trim_value", kPropertyTypeInteger, 0, -50, 50)}),
            [this](const PropertyList& properties) -> ReturnValue {
                ESP_LOGW(TAG, "收到设置微调命令，但舵机控制已禁用");
                                return "提示：此设备未配置舵机";
                            });

        // 获取微调 - 已禁用
        mcp_server.AddTool("self.liangji.get_trims", "获取当前的舵机微调设置（已禁用）", PropertyList(),
                           [this](const PropertyList& properties) -> ReturnValue {
                               return "提示：此设备未配置舵机";
                           });

        // 获取状态
        mcp_server.AddTool("self.liangji.get_status", "获取机器人状态",
                           PropertyList(), [this](const PropertyList& properties) -> ReturnValue {
                               return "idle";
                           });

        // 电池电量
        mcp_server.AddTool("self.battery.get_level", "获取机器人电池电量和充电状态", PropertyList(),
                           [](const PropertyList& properties) -> ReturnValue {
                               auto& board = Board::GetInstance();
                               int level = 0;
                               bool charging = false;
                               bool discharging = false;
                               board.GetBatteryLevel(level, charging, discharging);

                               std::string status =
                                   "{\"level\":" + std::to_string(level) +
                                   ",\"charging\":" + (charging ? "true" : "false") + "}";
                               return status;
                           });

        // WiFi IP
        mcp_server.AddTool("self.liangji.get_ip", "获取机器人WiFi IP地址", PropertyList(),
                           [](const PropertyList& properties) -> ReturnValue {
                               auto& wifi = WifiManager::GetInstance();
                               std::string ip = wifi.GetIpAddress();
                               if (ip.empty()) {
                                   return "{\"ip\":\"\",\"connected\":false}";
                               }
                               std::string status = "{\"ip\":\"" + ip + "\",\"connected\":true}";
                               return status;
                           });

        ESP_LOGI(TAG, "MCP工具注册完成（舵机控制已禁用，LED灯带控制已启用）");
    }

    ~LiangjiController() {
        delete led_controller_;
    }
};

static LiangjiController* g_liangji_controller = nullptr;

void InitializeLiangjiController(const HardwareConfig& hw_config, CircularStrip* led_strip);

void InitializeLiangjiController(const HardwareConfig& hw_config, CircularStrip* led_strip) {
    if (g_liangji_controller == nullptr) {
        g_liangji_controller = new LiangjiController(hw_config, led_strip);
        ESP_LOGI(TAG, "Liangji控制器已初始化（LED灯带控制已启用）");
    }
}
