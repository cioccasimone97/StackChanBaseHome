#include "Display.h"
#include "Screen.h"
#include "config.h"
#include "FaceModel.h"
#include <esp_camera.h>

namespace {
constexpr int W = 160, H = 120;
struct Face {
  int x, y, size;
};

Face previous = {}, target = {};
uint8_t* gray = nullptr;
camera_fb_t* frame = nullptr;
bool running = false, failed = false;
int startX, startY;
unsigned long lastFrame, lastDetection;

bool startCamera() {
  camera_config_t cfg = {};
  cfg.pin_pwdn = cfg.pin_reset = cfg.pin_xclk = -1;
  // Condivide il bus interno con il touch e gli altri sensori del CoreS3.
  cfg.pin_sccb_sda = cfg.pin_sccb_scl = -1;
  cfg.sccb_i2c_port = M5.In_I2C.getPort();
  cfg.pin_d0 = 39;
  cfg.pin_d1 = 40;
  cfg.pin_d2 = 41;
  cfg.pin_d3 = 42;
  cfg.pin_d4 = 15;
  cfg.pin_d5 = 16;
  cfg.pin_d6 = 48;
  cfg.pin_d7 = 47;
  cfg.pin_vsync = 46;
  cfg.pin_href = 38;
  cfg.pin_pclk = 45;
  cfg.xclk_freq_hz = 20000000;
  cfg.pixel_format = PIXFORMAT_RGB565;
  cfg.frame_size = FRAMESIZE_QVGA;
  cfg.fb_count = 2;
  cfg.fb_location = CAMERA_FB_IN_PSRAM;
  cfg.grab_mode = CAMERA_GRAB_LATEST;
  return esp_camera_init(&cfg) == ESP_OK;
}

// Cascata Pico v6. Ogni nodo confronta due pixel relativi al centro.
int scoreWindow(const uint8_t* center, int size) {
  int score = 0;
  for (const auto& tree : faceTrees) {
    int node = 1;
    while (node < 64) {
      const auto* p = tree.pixels + 4 * (node - 1);
      int a = ((p[0] * size) >> 8) * W + ((p[1] * size) >> 8);
      int b = ((p[2] * size) >> 8) * W + ((p[3] * size) >> 8);
      node = 2 * node + (center[a] - center[b] <= tree.threshold[node]);
    }
    score += tree.leaves[node - 64];
    if (score <= tree.cutoff) return 0;
  }
  return score - faceTrees[sizeof(faceTrees) / sizeof(faceTrees[0]) - 1].cutoff;
}

Face detectFace(const uint16_t* pixels) {
  for (int y = 0; y < H; ++y) {
    for (int x = 0; x < W; ++x) {
      uint16_t rgb = pixels[4 * W * y + 2 * x];
      gray[y * W + x] = 2 * (rgb >> 11) + 2 * ((rgb >> 5) & 63) + 2 * (rgb & 31);
    }
  }

  Face best = {};
  int bestScore = 0;
  for (int size = 24; size <= H; size += 2 * (size / 10)) {
    int half = size / 2;
    int step = size / 10;
    for (int y = half; y <= H - half; y += step) {
      for (int x = half; x <= W - half; x += step) {
        int score = scoreWindow(gray + y * W + x, size);
        if (score > bestScore) {
          bestScore = score;
          best = {x, y, size};
        }
      }
    }
  }
  return best;
}

int correction(int error) {
  if (abs(error) <= 7) return 0;
  return constrain(error * 2, -FOLLOW_MAX_STEP, FOLLOW_MAX_STEP);
}

void follow(Face face) {
  target = {};
  if (face.size && previous.size && abs(face.x - previous.x) < face.size / 2 &&
      abs(face.y - previous.y) < face.size / 2) {
    target = face;
    int dx = correction(W / 2 - face.x);
    int dy = correction(H / 2 - face.y);
    if (dx || dy) {
      auto angles = M5StackChan.Motion.getCurrentAngles();
      M5StackChan.Motion.move(constrain(angles.x + dx, -1280, 1280),
                              constrain(angles.y + dy, 0, 900), 300);
    }
  }
  previous = face;
}

bool tick(bool) {
  if (failed) return false;
  return !running || esp_camera_available_frames() || millis() - lastFrame >= FOLLOW_TIMEOUT_MS;
}

void fetch() {
  if (!running) {
    auto angles = M5StackChan.Motion.getCurrentAngles();
    startX = angles.x;
    startY = angles.y;
    gray = static_cast<uint8_t*>(malloc(W * H));
    running = gray && startCamera();
    failed = !running;
    lastFrame = lastDetection = millis();
    return;
  }

  if (esp_camera_available_frames()) frame = esp_camera_fb_get();
  if (!frame || frame->width != 2 * W || frame->height != 2 * H ||
      !frame->buf || frame->len < 8 * W * H || frame->format != PIXFORMAT_RGB565) {
    if (frame) esp_camera_fb_return(frame);
    frame = nullptr;
    failed = true;
    return;
  }
  lastFrame = millis();
  if (lastFrame - lastDetection >= FOLLOW_DETECT_MS) {
    lastDetection = lastFrame;
    follow(detectFace(reinterpret_cast<const uint16_t*>(frame->buf)));
  }
}

void draw() {
  if (failed) {
    showMessage("Camera non disponibile");
  } else if (!frame) {
    showMessage("Follow Me\nAvvio camera...");
  } else {
    auto& display = M5StackChan.Display();
    display.pushImage(0, 0, 2 * W, 2 * H, reinterpret_cast<uint16_t*>(frame->buf));
    esp_camera_fb_return(frame);
    frame = nullptr;
    if (target.size) {
      display.drawRect(2 * target.x - target.size, 2 * target.y - target.size,
                       2 * target.size, 2 * target.size, TFT_GREEN);
    }
  }
}

void leave() {
  if (running) {
    M5StackChan.Motion.move(startX, startY, 400);
    esp_camera_deinit();
  }
  free(gray);
  gray = nullptr;
  previous = target = {};
  failed = running = false;
}
}

Screen followMeScreen = {fetch, draw, nullptr, tick, 0, leave};
