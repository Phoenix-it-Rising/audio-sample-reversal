// wav_reverse.cpp
// Memory-sparing, block-reverse prototype for PCM/IEEE-float WAV.
// Writes canonical RIFF(WAVE) with original fmt + reversed data.
// Accepts audioFormat 1 (PCM) and 3 (IEEE float). Reverse is frame-wise (blockAlign).

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

// Little-endian stream helpers
static u32 read_u32_le(std::istream& s) {
    u8 b[4]; s.read(reinterpret_cast<char*>(b), 4);
    return (u32)b[0] | ((u32)b[1] << 8) | ((u32)b[2] << 16) | ((u32)b[3] << 24);
}
static u16 read_u16_le(std::istream& s) {
    u8 b[2]; s.read(reinterpret_cast<char*>(b), 2);
    return (u16)b[0] | ((u16)b[1] << 8);
}
static void write_u32_le(std::ostream& s, u32 v) {
    u8 b[4] = { (u8)(v & 0xFF), (u8)((v>>8)&0xFF), (u8)((v>>16)&0xFF), (u8)((v>>24)&0xFF) };
    s.write(reinterpret_cast<char*>(b), 4);
}
static void write_u16_le(std::ostream& s, u16 v) {
    u8 b[2] = { (u8)(v & 0xFF), (u8)((v>>8)&0xFF) };
    s.write(reinterpret_cast<char*>(b), 2);
}

struct Fmt {
    u16 audioFormat;   // 1 = PCM, 3 = IEEE float
    u16 numChannels;
    u32 sampleRate;
    u32 byteRate;
    u16 blockAlign;
    u16 bitsPerSample;
    u16 cbSize;        // optional (WAVEFORMATEX)
    std::vector<u8> extra;
};

// Helpers to parse little-endian numbers from a raw buffer with an offset cursor.
static u16 read_u16_le_from(const std::vector<u8>& buf, size_t& off) {
    u16 v = (u16)buf[off] | ((u16)buf[off + 1] << 8);
    off += 2; return v;
}
static u32 read_u32_le_from(const std::vector<u8>& buf, size_t& off) {
    u32 v = (u32)buf[off] | ((u32)buf[off + 1] << 8) | ((u32)buf[off + 2] << 16) | ((u32)buf[off + 3] << 24);
    off += 4; return v;
}

// Parse RIFF/WAVE and locate fmt + data.
// Returns false on failure.
bool parse_wav_header(std::ifstream& in,
                      Fmt& fmt,
                      u64& dataOffset,
                      u32& dataSize,
                      std::vector<u8>& rawFmtChunk)
{
    // RIFF header: "RIFF" + chunk size + "WAVE"
    char riff[4]; in.read(riff, 4);
    if (!in || std::strncmp(riff, "RIFF", 4) != 0) return false;
    (void)read_u32_le(in); // riffSize (fileSize - 8)
    char wave[4]; in.read(wave, 4);
    if (!in || std::strncmp(wave, "WAVE", 4) != 0) return false;

    bool gotFmt = false;
    bool gotData = false;
    dataOffset = 0; dataSize = 0;

    // Iterate chunks until we see 'fmt ' and 'data'
    while (in) {
        char id[4]; in.read(id, 4);
        if (!in) break;
        u32 size = read_u32_le(in);

        if (std::strncmp(id, "fmt ", 4) == 0) {
            rawFmtChunk.resize(size);
            in.read(reinterpret_cast<char*>(rawFmtChunk.data()), size);
            if (!in) return false;

            // Parse the fmt payload
            size_t off = 0;
            // At least 16 bytes for PCM/WAVEFORMAT
            if (rawFmtChunk.size() < 16) return false;

            fmt.audioFormat  = read_u16_le_from(rawFmtChunk, off);
            fmt.numChannels  = read_u16_le_from(rawFmtChunk, off);
            fmt.sampleRate   = read_u32_le_from(rawFmtChunk, off);
            fmt.byteRate     = read_u32_le_from(rawFmtChunk, off);
            fmt.blockAlign   = read_u16_le_from(rawFmtChunk, off);
            fmt.bitsPerSample= read_u16_le_from(rawFmtChunk, off);

            fmt.cbSize = 0;
            fmt.extra.clear();

            // WAVEFORMATEX: if payload > 16, next 2 bytes are cbSize, followed by cbSize bytes
            if (rawFmtChunk.size() >= 18) {
                fmt.cbSize = read_u16_le_from(rawFmtChunk, off);
                if (fmt.cbSize > 0) {
                    size_t remaining = rawFmtChunk.size() - off;
                    size_t toCopy = std::min(remaining, (size_t)fmt.cbSize);
                    fmt.extra.assign(rawFmtChunk.begin() + off, rawFmtChunk.begin() + off + toCopy);
                    off += toCopy;
                }
            }
            gotFmt = true;
        }
        else if (std::strncmp(id, "data", 4) == 0) {
            dataOffset = (u64)in.tellg();
            dataSize   = size;
            in.seekg(size, std::ios::cur);
            gotData = true;
        }
        else {
            // Skip unknown chunk (metadata etc.)
            in.seekg(size, std::ios::cur);
        }

        if (gotFmt && gotData) break;
    }

    // If we didn't encounter 'data' yet, continue scanning (some files place metadata before data)
    if (!gotData) {
        while (in) {
            char id[4]; in.read(id, 4);
            if (!in) break;
            u32 size = read_u32_le(in);
            if (std::strncmp(id, "data", 4) == 0) {
                dataOffset = (u64)in.tellg();
                dataSize   = size;
                gotData    = true;
                break;
            } else {
                in.seekg(size, std::ios::cur);
            }
        }
    }

    return gotFmt && gotData;
}

// Write canonical RIFF(WAVE) with the original fmt chunk and a new data chunk header.
void write_minimal_header(std::ofstream& out, const std::vector<u8>& rawFmtChunk, u32 dataSize)
{
    // RIFF
    out.write("RIFF", 4);
    // RIFF size = 4 ("WAVE") + (8 + fmtSize) + (8 + dataSize)
    u32 riffSize = 4 + (8 + (u32)rawFmtChunk.size()) + (8 + dataSize);
    write_u32_le(out, riffSize);
    out.write("WAVE", 4);

    // fmt  chunk
    out.write("fmt ", 4);
    write_u32_le(out, (u32)rawFmtChunk.size());
    out.write(reinterpret_cast<const char*>(rawFmtChunk.data()), rawFmtChunk.size());

    // data chunk header
    out.write("data", 4);
    write_u32_le(out, dataSize);
}

// Reverse frames inside a block in-place (frame size = blockAlign)

// Reverse frames inside a buffer in place.
// Each frame has size = blockAlign (one interleaved multi-channel sample).

static void reverse_frames_in_block(std::vector<u8>& buf, size_t frameSize) {
    if (buf.empty() || frameSize == 0) return;
    size_t nFrames = buf.size() / frameSize;
    if (nFrames == 0) return;
    // Two-pointer swap: first frame <-> last frame, etc.
    for (size_t i = 0, j = nFrames - 1; i < j; ++i, --j) {
        u8* a = buf.data() + i * frameSize;
        u8* b = buf.data() + j * frameSize;
        for (size_t k = 0; k < frameSize; ++k) std::swap(a[k], b[k]);
    }
}

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::cerr << "Usage: wav_reverse <input.wav> <output.wav>\n";
        return 1;
    }
    std::string inPath  = argv[1];
    std::string outPath = argv[2];

    std::ifstream in(inPath, std::ios::binary);
    if (!in) { std::cerr << "Failed to open input\n"; return 1; }

    Fmt fmt{}; u64 dataOffset = 0; u32 dataSize = 0; std::vector<u8> rawFmtChunk;
    if (!parse_wav_header(in, fmt, dataOffset, dataSize, rawFmtChunk)) {
        std::cerr << "Invalid or unsupported RIFF/WAVE (need fmt and data)\n";
        return 1;
    }

    // Accept PCM=1 or IEEE float=3 (prototype scope)
    if (!(fmt.audioFormat == 1 || fmt.audioFormat == 3)) {
        std::cerr << "Unsupported audioFormat (only PCM=1 or IEEE float=3)\n";
        return 1;
    }
    if (fmt.blockAlign == 0) {
        std::cerr << "Invalid blockAlign\n";
        return 1;
    }

    std::ofstream out(outPath, std::ios::binary);
    if (!out) { std::cerr << "Failed to open output\n"; return 1; }

    // Write canonical header (RIFF/WAVE + original fmt + data header)
    write_minimal_header(out, rawFmtChunk, dataSize);

    // Stream from end of data, reversing frames inside each block
    // frameSize = fmt.blockAlign; targetBlock = 8 MB aligned to frameSize.
    const size_t frameSize   = fmt.blockAlign;                // one interleaved multi-channel frame
    const size_t targetBlock = 8ull * 1024 * 1024;            // 8 MB target
    const size_t blockSize   = std::max(frameSize, (targetBlock / frameSize) * frameSize);

    u64 dataEnd   = dataOffset + dataSize;
    u64 remaining = dataSize;

    std::vector<u8> buf;
    while (remaining > 0) {
        size_t toRead = (remaining >= blockSize) ? blockSize : (size_t)remaining;
        toRead = (toRead / frameSize) * frameSize; // align to frame boundary
        u64 blockStart = dataEnd - toRead;

        // Read a block from the end of the data chunk
        in.seekg(blockStart, std::ios::beg);
        buf.resize(toRead);
        in.read(reinterpret_cast<char*>(buf.data()), toRead);
        if (!in) { std::cerr << "Read error\n"; return 1; }

        // In-place reversal of frame order within this block
        reverse_frames_in_block(buf, frameSize);

        // Write the reversed block to the output stream
        out.write(reinterpret_cast<const char*>(buf.data()), toRead);
        if (!out) { std::cerr << "Write error\n"; return 1; }

        dataEnd   -= toRead;
        remaining -= toRead;
    }

    std::cout << "Wrote reversed audio to: " << outPath << "\n";
    return 0;
}
