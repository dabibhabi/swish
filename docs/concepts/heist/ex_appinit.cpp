if (const char* cam = std::getenv("SWISH_CAMERA"))  // screenshots: "chase", "hood", "helicopter", ...
    for (CameraMode m = CameraMode::Cockpit; m != CameraMode::Count;
         m            = static_cast<CameraMode>(static_cast<int>(m) + 1))
        if (camera_mode_name(m) == cam) m_camera_ctl.set_mode(m);
if (const char* h = std::getenv("SWISH_HELI")) {  // screenshots: "radius_m,yaw_deg,pitch_deg" (overheads)
    float r = 55.0f, yaw = 0.0f, pitch = 0.0f;
    std::sscanf(h, "%f,%f,%f", &r, &yaw, &pitch);
    if (!std::isfinite(r) || !std::isfinite(yaw) || !std::isfinite(pitch)) r = 55.0f, yaw = pitch = 0.0f;
    m_camera_ctl.set_heli(util::units::m(r), yaw, pitch);  // set_heli clamps radius and pitch
}
if (const char* tod = std::getenv("SWISH_TOD")) {  // screenshots: TimeOfDay index (4 = Evening / dusk)
    m_renderer->debug_params().skyProcedural = true;
    constexpr int kMaxTod                    = static_cast<int>(TimeOfDay::Count) - 1;
    m_renderer->debug_params().timeOfDay     = std::clamp(std::atoi(tod), 0, kMaxTod);
}
    }
