#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

constexpr int SAMPLE_RATE = 44100;
constexpr int FPS = 60;
constexpr int WIDTH = 1280;
constexpr int HEIGHT = 720;
constexpr float DURATION = 8.0f;
constexpr float FREQ = 65.406f; // C2
constexpr int SEGMENTS = 32;

// ================= WAV =================

void writeWav(const std::string& name, const std::vector<float>& data) {
    std::ofstream f(name, std::ios::binary);

    int32_t dataSize = data.size() * sizeof(int16_t);
    int32_t chunkSize = 36 + dataSize;

    f.write("RIFF", 4);
    f.write(reinterpret_cast<const char*>(&chunkSize), 4);
    f.write("WAVEfmt ", 8);

    int32_t subSize = 16;
    int16_t format = 1;
    int16_t channels = 1;
    int32_t sampleRate = SAMPLE_RATE;
    int32_t byteRate = SAMPLE_RATE * 2;
    int16_t blockAlign = 2;
    int16_t bits = 16;

    f.write(reinterpret_cast<const char*>(&subSize), 4);
    f.write(reinterpret_cast<const char*>(&format), 2);
    f.write(reinterpret_cast<const char*>(&channels), 2);
    f.write(reinterpret_cast<const char*>(&sampleRate), 4);
    f.write(reinterpret_cast<const char*>(&byteRate), 4);
    f.write(reinterpret_cast<const char*>(&blockAlign), 2);
    f.write(reinterpret_cast<const char*>(&bits), 2);

    f.write("data", 4);
    f.write(reinterpret_cast<const char*>(&dataSize), 4);

    for (float s : data) {
        int16_t v = (int16_t)(std::clamp(s, -1.0f, 1.0f) * 32767);
        f.write(reinterpret_cast<const char*>(&v), 2);
    }
}

// ================= CRACKED SAW =================

float segmentOffsets[SEGMENTS] = {
     0.00f, -0.08f,  0.03f, -0.05f,  0.10f, -0.02f,  0.06f, -0.09f,
     0.04f, -0.01f,  0.08f, -0.06f,  0.02f, -0.10f,  0.07f, -0.03f,
     0.05f, -0.04f,  0.09f, -0.07f,  0.01f, -0.08f,  0.06f, -0.02f,
     0.10f, -0.05f,  0.03f, -0.09f,  0.04f, -0.01f,  0.07f, -0.06f
};

float crackedSaw(float phase) {
    int seg = int(phase * SEGMENTS);
    if (seg >= SEGMENTS) seg = SEGMENTS - 1;

    float base = (float(seg) / float(SEGMENTS)) * 2.0f - 1.0f;
    float y = base + segmentOffsets[seg];

    return std::tanh(2.5f * y);
}

// ================= VISUAL =================

void drawVerticalLine(std::vector<uint8_t>& img, int x, int y0, int y1) {
    if (y0 > y1) std::swap(y0, y1);
    for (int y = y0; y <= y1; ++y) {
        if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
            int i = (y * WIDTH + x) * 3;
            img[i] = img[i+1] = img[i+2] = 255;
        }
    }
}

void writeFrame(int index) {
    std::vector<uint8_t> img(WIDTH * HEIGHT * 3, 0);

    int prevSeg = -1;
    int prevY = 0;

    for (int x = 0; x < WIDTH; ++x) {
        float phase = float(x) / float(WIDTH);

        int seg = int(phase * SEGMENTS);
        if (seg >= SEGMENTS) seg = SEGMENTS - 1;

        float yVal = crackedSaw(phase);
        int y = int((1.0f - (yVal * 0.5f + 0.5f)) * HEIGHT);

        // dibujar salto EXACTO en el final del escalón anterior
        if (seg != prevSeg && x > 0) {
            drawVerticalLine(img, x - 1, prevY, y);
        }

        // dibujar tramo horizontal
        if (y >= 0 && y < HEIGHT) {
            int i = (y * WIDTH + x) * 3;
            img[i] = img[i+1] = img[i+2] = 255;
        }

        prevSeg = seg;
        prevY = y;
    }

    std::ostringstream name;
    name << "frame_" << std::setw(5) << std::setfill('0') << index << ".ppm";

    std::ofstream f(name.str(), std::ios::binary);
    f << "P6\n" << WIDTH << " " << HEIGHT << "\n255\n";
    f.write(reinterpret_cast<char*>(img.data()), img.size());
}

// ================= MAIN =================

int main() {
    int totalSamples = SAMPLE_RATE * DURATION;
    int totalFrames = FPS * DURATION;

    std::vector<float> audio;
    audio.reserve(totalSamples);

    float phase = 0.0f;
    float inc = FREQ / SAMPLE_RATE;

    for (int i = 0; i < totalSamples; ++i) {
        audio.push_back(crackedSaw(phase));
        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
    }

    writeWav("audio.wav", audio);

    for (int i = 0; i < totalFrames; ++i)
        writeFrame(i);

    return 0;
}
