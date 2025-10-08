#include "../../modules.h"
#include <chrono>
#include <thread>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <random>

void modules::desync() {
    static bool was_enabled = false;
    static bool cycle_active = false;
    static std::chrono::steady_clock::time_point last_change_time;
    static bool is_currently_lagging = false;

    while (true) {
        if (!Headers::focused) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }
        bool normal_desync_active = Headers::misc::desync_enabled && !Headers::misc::desync_interval_enabled;
        bool interval_desync_active = Headers::misc::desync_enabled && Headers::misc::desync_interval_enabled;

        Headers::misc::desyncbind.update();
        bool is_now_pressed = Headers::misc::desyncbind.enabled;

        if (normal_desync_active) {
            if (!was_enabled && is_now_pressed) {
                try {
                    write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 0);
                }
                catch (...) {
                    try {
                        write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 0);
                    }
                    catch (...) {}
                }
            }

            if (was_enabled && !is_now_pressed) {
                try {
                    write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 1000);
                }
                catch (...) {
                    try {
                        write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 1000);
                    }
                    catch (...) {}
                }
            }
        }
        else if (interval_desync_active) {
            if (!was_enabled && is_now_pressed) {
                try {
                    write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 0);
                }
                catch (...) {
                    try {
                        write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 0);
                    }
                    catch (...) {}
                }
                cycle_active = true;
                is_currently_lagging = true;
                last_change_time = std::chrono::steady_clock::now();

                Headers::misc::desync_interval_is_lagging = true;
                int hold_time_lag = (Headers::misc::desync_pulse_interval_ms * 15 > 50) ? Headers::misc::desync_pulse_interval_ms * 15 : 50;
                Headers::misc::desync_interval_total_time = hold_time_lag / 1000.0f;
                Headers::misc::desync_interval_time_left = Headers::misc::desync_interval_total_time;
            }

            if (is_now_pressed && cycle_active) {
                auto now = std::chrono::steady_clock::now();
                auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_change_time).count();

                if (is_currently_lagging) {
                    int hold_time_lag = (Headers::misc::desync_pulse_interval_ms * 15 > 50) ? Headers::misc::desync_pulse_interval_ms * 15 : 50;
                    Headers::misc::desync_interval_is_lagging = true;
                    Headers::misc::desync_interval_total_time = hold_time_lag / 1000.0f;
                    Headers::misc::desync_interval_time_left = fmax(0.0f, (hold_time_lag - elapsed_ms) / 1000.0f);

                    if (elapsed_ms >= hold_time_lag) {
                        try {
                            write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 1000);
                        }
                        catch (...) {
                            try {
                                write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 1000);
                            }
                            catch (...) {}
                        }
                        is_currently_lagging = false;
                        last_change_time = now;

                        Headers::misc::desync_interval_is_lagging = false;
                        int hold_time_normal = (Headers::misc::desync_pulse_interval_ms * 20 > 100) ? Headers::misc::desync_pulse_interval_ms * 20 : 100;
                        Headers::misc::desync_interval_total_time = hold_time_normal / 1000.0f;
                        Headers::misc::desync_interval_time_left = hold_time_normal / 1000.0f;
                    }
                }
                else {
                    int hold_time_normal = (Headers::misc::desync_pulse_interval_ms * 20 > 100) ? Headers::misc::desync_pulse_interval_ms * 20 : 100;
                    Headers::misc::desync_interval_is_lagging = false;
                    Headers::misc::desync_interval_total_time = hold_time_normal / 1000.0f;
                    Headers::misc::desync_interval_time_left = fmax(0.0f, (hold_time_normal - elapsed_ms) / 1000.0f);
                    if (elapsed_ms >= hold_time_normal) {
                        try {
                            write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 0);
                        }
                        catch (...) {
                            try {
                                write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 0);
                            }
                            catch (...) {}
                        }
                        is_currently_lagging = true;
                        last_change_time = now;
                        Headers::misc::desync_interval_is_lagging = true;
                        int hold_time_lag = (Headers::misc::desync_pulse_interval_ms * 15 > 50) ? Headers::misc::desync_pulse_interval_ms * 15 : 50;
                        Headers::misc::desync_interval_total_time = hold_time_lag / 1000.0f;
                        Headers::misc::desync_interval_time_left = hold_time_lag / 1000.0f;
                    }
                }
            }

            if (was_enabled && !is_now_pressed) {
                try {
                    write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 1000);
                }
                catch (...) {
                    try {
                        write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 1000);
                    }
                    catch (...) {}
                }
                cycle_active = false;
                is_currently_lagging = false;

                Headers::misc::desync_interval_is_lagging = false;
                Headers::misc::desync_interval_time_left = 0.0f;
                Headers::misc::desync_interval_total_time = 0.0f;
            }
        }
        else {
            try {
                write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBps, 1000);
            }
            catch (...) {
                try {
                    write<int>(base_address + offsets::PhysicsSenderMaxBandwidthBpsScaling, 1000);
                }
                catch (...) {}
            }
            cycle_active = false;
            is_currently_lagging = false;
            Headers::misc::desync_interval_is_lagging = false;
            Headers::misc::desync_interval_time_left = 0.0f;
            Headers::misc::desync_interval_total_time = 0.0f;
        }

        was_enabled = is_now_pressed;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}