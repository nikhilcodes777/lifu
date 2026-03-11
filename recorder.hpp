#pragma once

struct FfmpegRecorder {
    FILE*  pipe        = nullptr;
    bool   recording   = false;
    f32    elapsed     = 0.f;    
    f32    target_dur  = 0.f;   
    i32    width       = 0;
    i32    height      = 0;
    usize  frame_count = 0;

    std::vector<u8> pixels;

    bool start(i32 w, i32 h, f32 fps, const char* out_path, f32 stop_after_seconds = 0.f) {
        if (recording) return false;
        width  = w;
        height = h;
        target_dur  = stop_after_seconds;
        elapsed     = 0.f;
        frame_count = 0;
        pixels.resize((usize)w * (usize)h * 4);

        char cmd[1024];
        snprintf(cmd, sizeof(cmd),
            "ffmpeg -y"
            " -f rawvideo"
            " -pix_fmt rgba"
            " -s %dx%d"
            " -r %.2f"
            " -i pipe:0"
            " -c:v libx264"
            " -crf 18"
            " -preset fast"
            " -pix_fmt yuv420p"
            " \"%s\""
            " 2>/dev/null",
            w, h, (double)fps, out_path);

        pipe = popen(cmd, "w");
        if (!pipe) return false;

        recording = true;
        TraceLog(LOG_INFO, "RECORDER: started → %s", out_path);
        return true;
    }

    bool captureFrame(f32 dt) {
        if (!recording || !pipe) return false;

        elapsed += dt;

        Image frame = LoadImageFromScreen();
        ImageFormat(&frame, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

        const usize byte_count = (usize)frame.width * (usize)frame.height * 4;
        fwrite(frame.data, 1, byte_count, pipe);
        fflush(pipe);
        UnloadImage(frame);

        ++frame_count;

        if (target_dur > 0.f && elapsed >= target_dur) {
            stop();
            return false;
        }
        return true;
    }

    void stop() {
        if (!recording) return;
        recording = false;
        if (pipe) { pclose(pipe); pipe = nullptr; }
        TraceLog(LOG_INFO, "RECORDER: stopped after %.1fs / %zu frames", elapsed, frame_count);
    }

    ~FfmpegRecorder() { stop(); }
};

