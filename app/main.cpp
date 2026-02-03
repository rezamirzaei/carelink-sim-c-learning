extern "C" {
#include "carelink/sim/simulator.h"
}

#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cstdio>
#include <cstring>

namespace {

const char* task_state_to_string(TaskState state) {
    switch (state) {
    case TASK_STATE_READY:
        return "Ready";
    case TASK_STATE_SLEEPING:
        return "Sleeping";
    case TASK_STATE_WAITING:
        return "Waiting";
    case TASK_STATE_DONE:
        return "Done";
    }
    return "Unknown";
}

const char* radio_mode_to_string(RadioMode mode) {
    switch (mode) {
    case RADIO_MODE_OFF:
        return "Off";
    case RADIO_MODE_RX:
        return "Rx";
    case RADIO_MODE_TX:
        return "Tx";
    }
    return "Unknown";
}

ImVec4 level_color(LogLevel level) {
    switch (level) {
    case LOG_LEVEL_TRACE:
        return {0.7f, 0.7f, 0.7f, 1.0f};
    case LOG_LEVEL_DEBUG:
        return {0.4f, 0.8f, 1.0f, 1.0f};
    case LOG_LEVEL_INFO:
        return {0.9f, 0.9f, 0.9f, 1.0f};
    case LOG_LEVEL_WARN:
        return {1.0f, 0.85f, 0.2f, 1.0f};
    case LOG_LEVEL_ERROR:
        return {1.0f, 0.35f, 0.35f, 1.0f};
    }
    return {1.0f, 1.0f, 1.0f, 1.0f};
}

struct PlotRing {
    static constexpr int kMax = 512;
    float v[kMax]{};
    int head = 0;
    int size = 0;

    void push(float value) {
        v[head] = value;
        head = (head + 1) % kMax;
        if (size < kMax) {
            ++size;
        }
    }

    void plot(const char* label, float scale_min = 0.0f, float scale_max = 0.0f) const {
        if (size == 0) {
            ImGui::TextUnformatted("(no samples)");
            return;
        }
        ImGui::PlotLines(label, v, kMax, head, nullptr, scale_min, scale_max, ImVec2(0, 80));
    }
};

} // namespace

int main() {
    if (!glfwInit()) {
        std::fprintf(stderr, "glfwInit() failed\n");
        return 1;
    }

#if __APPLE__
    const char* glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

    GLFWwindow* window = glfwCreateWindow(1280, 720, "CareLink Embedded Simulator (Pure C/ImGui)", nullptr, nullptr);
    if (window == nullptr) {
        std::fprintf(stderr, "glfwCreateWindow() failed\n");
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    Simulator sim;
    simulator_init(&sim);
    bool running = true;
    float step_ms = 20.0f;

    PlotRing battery_plot;
    PlotRing current_plot;

    LogEntry log_entries[LOG_BUFFER_CAPACITY];
    TaskSnapshot task_snapshots[MAX_TASKS];

    float last_avg_current = 0.0f;  /* Store average current from last tick */
    float last_peak_current = 0.0f; /* Store peak current from last tick */

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("CareLink Simulator");
        ImGui::Text("Sim time: %.3f s", static_cast<double>(simulator_now(&sim)) / 1000000.0);

        if (ImGui::Button(running ? "Pause" : "Run")) {
            running = !running;
        }
        ImGui::SameLine();
        if (ImGui::Button("Step")) {
            simulator_tick(&sim, static_cast<SimDuration>(step_ms * 1000.0f));
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset")) {
            simulator_init(&sim);
            battery_plot = {};
            current_plot = {};
            running = true;
        }

        ImGui::SliderFloat("Step (ms)", &step_ms, 1.0f, 200.0f, "%.0f");

        ImGui::SeparatorText("Inject");
        if (ImGui::Button("Inject fall")) {
            simulator_inject_fall(&sim);
        }
        ImGui::SameLine();
        if (ImGui::Button("Press button")) {
            simulator_press_button(&sim);
        }

        ImGui::SeparatorText("Link");
        LinkParams params = link_get_params(simulator_get_link(&sim));
        float loss = static_cast<float>(params.packet_loss);
        int latency_ms = static_cast<int>(params.latency / 1000);
        int jitter_ms = static_cast<int>(params.jitter / 1000);
        if (ImGui::SliderFloat("Packet loss", &loss, 0.0f, 0.5f, "%.3f")) {
            params.packet_loss = loss;
        }
        if (ImGui::SliderInt("Latency (ms)", &latency_ms, 0, 200)) {
            params.latency = latency_ms * 1000;
        }
        if (ImGui::SliderInt("Jitter (ms)", &jitter_ms, 0, 200)) {
            params.jitter = jitter_ms * 1000;
        }
        link_set_params(simulator_get_link(&sim), params);

        /* Get power tracker pointer first */
        PowerTracker* power = simulator_get_power(&sim);

        /* Run simulation BEFORE reading power metrics */
        if (running) {
            simulator_tick(&sim, static_cast<SimDuration>(step_ms * 1000.0f));
            /* Get peak BEFORE reset */
            last_peak_current = static_cast<float>(power_tracker_get_peak_current(power));
            /* Reset stats for next tick */
            (void)power_tracker_get_average_current_and_reset(power);
        }

        ImGui::SeparatorText("Power");
        const float battery = static_cast<float>(power_tracker_battery_percent(power));

        /* Always show peak current on the plot to ensure short spikes are visible */
        float display_current = last_peak_current;
        if (display_current < 0.01f) display_current = 0.01f;

        ImGui::Text("Battery: %.1f%% (%.1f / %.1f mAh)", battery, power_tracker_remaining_mAh(power),
                    power->battery_capacity_mAh);
        ImGui::Text("Radio mode: %s  |  Sensor: %s",
                    radio_mode_to_string(power->radio_mode),
                    power->sensor_active ? "ON" : "OFF");
        ImGui::Text("Peak current: %.3f mA", last_peak_current);
        battery_plot.push(battery);
        current_plot.push(display_current);
        battery_plot.plot("Battery %", 0.0f, 100.0f);
        current_plot.plot("Current (mA)", 0.0f, 15.0f);

        ImGui::SeparatorText("Device/Server");
        DeviceStatus ds = device_get_status(simulator_get_device(&sim));
        ServerStatus ss = server_get_status(simulator_get_server(&sim));
        ImGui::Text("Device: connected=%s handshake=%s adv=%ums conn=%ums tx_seq=%u rx_seq=%u",
                    ds.connected ? "yes" : "no", ds.handshake_complete ? "yes" : "no", ds.adv_interval_ms,
                    ds.conn_interval_ms, ds.tx_seq, ds.rx_seq);
        ImGui::Text("Server: connected=%s handshake=%s last_batt=%u%% tx_seq=%u rx_seq=%u",
                    ss.connected ? "yes" : "no", ss.handshake_complete ? "yes" : "no", ss.last_battery_percent,
                    ss.tx_seq, ss.rx_seq);

        ImGui::SeparatorText("RTOS Tasks");
        size_t task_count = simulator_get_tasks(&sim, task_snapshots, MAX_TASKS);
        if (ImGui::BeginTable("tasks", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("ID");
            ImGui::TableSetupColumn("Name");
            ImGui::TableSetupColumn("Prio");
            ImGui::TableSetupColumn("State");
            ImGui::TableSetupColumn("Wait");
            ImGui::TableSetupColumn("Wake (ms)");
            ImGui::TableHeadersRow();
            for (size_t i = 0; i < task_count; ++i) {
                const TaskSnapshot& t = task_snapshots[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%llu", static_cast<unsigned long long>(t.id));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(t.name);
                ImGui::TableNextColumn();
                ImGui::Text("%d", t.priority);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(task_state_to_string(t.state));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(t.waiting_on);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", static_cast<double>(t.wake_time) / 1000.0);
            }
            ImGui::EndTable();
        }

        ImGui::SeparatorText("Logs");
        size_t log_count = logger_snapshot(simulator_get_logger(&sim), log_entries, LOG_BUFFER_CAPACITY);
        ImGui::BeginChild("log_scroll", ImVec2(0, 180), true);
        for (size_t i = 0; i < log_count; ++i) {
            const LogEntry& e = log_entries[i];
            const double t = static_cast<double>(e.at) / 1000000.0;
            ImGui::TextColored(level_color(e.level), "[%7.3f] %s", t, e.message);
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
            ImGui::SetScrollHereY(1.0f);
        }
        ImGui::EndChild();

        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
