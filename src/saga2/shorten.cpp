/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "saga2/shorten.h"
#include "platform/runtime.h"
#include <bit>

// Original decoder based on etree's Shorten 3.6.1 and Java-Shorten-decoder:
// http://shnutils.freeshell.org/shorten/
// https://github.com/soiaf/Java-Shorten-decoder
// Based on the imported SAGA2 Shorten decoder. Preserve the original raw PCM
// format and 22050 Hz rate; bound reads and keep predictor history across blocks.
namespace Saga2 {
namespace {
constexpr size_t kMaxDecodedBytes = 32 * 1024 * 1024;
constexpr unsigned kMaxBlock = 65536;
constexpr unsigned kMaxHistory = 64;

class RiceReader {
    Native::ReadStream& _stream;
    byte _byte = 0;
    unsigned _bits = 0;

    unsigned bit() {
        if (!_bits) {
            if (_stream.read(&_byte, 1) != 1)
                throw std::runtime_error("Truncated Shorten bitstream");
            _bits = 8;
        }
        return (_byte >> --_bits) & 1;
    }

  public:
    explicit RiceReader(Native::ReadStream& stream) : _stream(stream) {}
    uint32 rice(unsigned bits) {
        if (bits > 31)
            throw std::runtime_error("Invalid Shorten Rice width");
        uint64 value = 0;
        while (!bit()) {
            if (++value > (UINT32_MAX >> bits))
                throw std::runtime_error("Shorten Rice value overflow");
        }
        for (unsigned i = 0; i < bits; ++i)
            value = value * 2 + bit();
        return uint32(value);
    }
    int32 signedRice(int bits) {
        if (bits < -1 || bits > 30)
            throw std::runtime_error("Invalid Shorten residual width");
        const uint32 value = rice(unsigned(bits + 1));
        return value & 1 ? ~int32(value >> 1) : int32(value >> 1);
    }
    uint32 integer(unsigned bits, unsigned version) { return rice(version == 0 ? bits : rice(2)); }
};

int32 checkedSample(int64 value) {
    if (value < INT32_MIN || value > INT32_MAX)
        throw std::runtime_error("Shorten predictor overflow");
    return int32(value);
}

struct PredictorBlock {
	unsigned command, version, maxLpc, wrap, blockSize;
	int energy;
	int64 center;
};

void readLpcCoefficients(RiceReader &reader, std::array<int32, kMaxHistory> &coefficients,
						 unsigned order) {
	for (unsigned i = 0; i < order; ++i) {
		coefficients[i] = reader.signedRice(5);
		if (coefficients[i] < -65535 || coefficients[i] > 65535)
			throw std::runtime_error("Invalid Shorten LPC coefficient");
	}
}

void configureFixedPredictor(std::array<int32, kMaxHistory> &coefficients, unsigned order) {
	coefficients[0] = order;
	if (order >= 2)
		coefficients[1] = order == 2 ? -1 : -3;
	if (order == 3)
		coefficients[2] = 1;
}

void decodeResiduals(RiceReader &reader, std::vector<int32> &data, const PredictorBlock &block,
					 const std::array<int32, kMaxHistory> &coefficients, unsigned order) {
	const auto [command, version, maxLpc, wrap, blockSize, energy, center] = block;
	for (unsigned i = 0; i < blockSize; ++i) {
		int64 value = 0;
		if (command != 8) {
			int64 prediction = command == 7 ? (version >= 2 ? 32 : 0) : (order ? 0 : center);
			for (unsigned j = 0; j < order; ++j)
				prediction += int64(coefficients[j]) * data[wrap + i - j - 1];
			if (command == 7)
				prediction >>= 5;
			value = int64(reader.signedRice(energy)) + prediction;
		}
		data[wrap + i] = checkedSample(value);
	}
}

void applyPredictorOffset(std::vector<int32> &data, unsigned first, unsigned end, int64 offset) {
	for (unsigned i = first; i < end; ++i)
		data[i] = checkedSample(int64(data[i]) + offset);
}

unsigned prepareLpc(RiceReader &reader, std::array<int32, kMaxHistory> &coefficients,
                    unsigned maxOrder) {
	const unsigned order = reader.rice(2);
	if (order > maxOrder)
		throw std::runtime_error("Shorten LPC order exceeds history");
	readLpcCoefficients(reader, coefficients, order);
	return order;
}

void decodePredictor(RiceReader &reader, std::vector<int32> &data, const PredictorBlock &block) {
	const auto [command, version, maxLpc, wrap, blockSize, energy, center] = block;
	std::array<int32, kMaxHistory> coefficients{};
	if (command != 7) {
		const unsigned order = command <= 3 ? command : 0;
		configureFixedPredictor(coefficients, order);
		decodeResiduals(reader, data, block, coefficients, order);
		return;
	}

	const unsigned order = prepareLpc(reader, coefficients, maxLpc);
	applyPredictorOffset(data, wrap - order, wrap, -center);
	decodeResiduals(reader, data, block, coefficients, order);
	applyPredictorOffset(data, wrap, wrap + blockSize, center);
}

struct HistoryBlock {
	unsigned meanCount, version, blockSize, wrap, shift;
};
void retainPredictorHistory(std::vector<int32> &data, std::vector<int32> &offset,
							const HistoryBlock &block) {
	const auto [meanCount, version, blockSize, wrap, shift] = block;
	if (meanCount) {
		int64 sum = version < 2 ? 0 : blockSize / 2;
		for (unsigned i = 0; i < blockSize; ++i)
			sum += data[wrap + i];
		std::move(offset.begin() + 1, offset.end(), offset.begin());
		offset.back() = checkedSample((sum / blockSize) * (version >= 2 ? int64(1) << shift : 1));
	}
	// Retain unshifted predictor history, including across short final blocks.
	std::copy(data.begin() + blockSize, data.begin() + blockSize + wrap, data.begin());
	for (unsigned i = 0; i < blockSize; ++i)
		data[wrap + i] =
			shift == 32 ? 0 : checkedSample(int64(data[wrap + i]) * (int64(1) << shift));
}

void appendDecodedByte(std::vector<byte> &output, byte value) {
	if (output.size() == kMaxDecodedBytes)
		throw std::runtime_error("Shorten output exceeds voice limit");
	output.push_back(value);
}

int64 predictorCenter(const std::vector<int32> &offset, const HistoryBlock &block) {
	if (!block.meanCount)
		return offset[0];
	int64 center = block.version < 2 ? 0 : block.meanCount / 2;
	for (auto value : offset)
		center += value;
	center /= block.meanCount;
	if (block.version >= 2)
		center >>= block.shift;
	return center;
}

struct PcmBlock {
	unsigned channels, wrap, blockSize;
	bool wide, unsignedPcm;
};

void appendPcmBlock(std::vector<byte> &output, const std::array<std::vector<int32>, 2> &buffer,
					const PcmBlock &block) {
	const auto [channels, wrap, blockSize, wide, unsignedPcm] = block;
	const int low = unsignedPcm ? 0 : (wide ? -32768 : -128);
	const int high = unsignedPcm ? (wide ? 65535 : 255) : (wide ? 32767 : 127);
	for (unsigned i = 0; i < blockSize; ++i) {
		for (unsigned c = 0; c < channels; ++c) {
			const uint16 value = uint16(std::clamp(buffer[c][wrap + i], low, high));
			appendDecodedByte(output, byte(value));
			if (wide)
				appendDecodedByte(output, byte(value >> 8));
		}
	}
}

int residualEnergy(RiceReader &reader, unsigned command, unsigned version) {
	const uint32 residual = command == 8 ? 0 : reader.rice(3);
	if (residual > 31)
		throw std::runtime_error("Invalid Shorten residual size");
	const int energy = int(residual) - (version == 0 && command != 8 ? 1 : 0);
	if (energy < -1 || energy > 30)
		throw std::runtime_error("Invalid Shorten residual size");
	return energy;
}

void readVerbatimBytes(RiceReader &reader, std::vector<byte> &output) {
	unsigned count = reader.rice(5);
	if (count > kMaxDecodedBytes - output.size())
		throw std::runtime_error("Invalid Shorten verbatim length");
	while (count--)
		appendDecodedByte(output, byte(reader.rice(8)));
}

unsigned readBlockSize(RiceReader &reader, unsigned blockSize, unsigned version, unsigned channel) {
	const unsigned next = reader.integer(std::bit_width(blockSize) - 1, version);
	if (channel || !next || next > kMaxBlock)
		throw std::runtime_error("Invalid Shorten block size");
	return next;
}

struct ShortenHeader {
    unsigned version;
    bool wide, unsignedPcm;
    unsigned channels, blockSize, maxLpc, meanCount;
};

bool validDimensions(unsigned blockSize, unsigned maxLpc, unsigned meanCount, unsigned skip) {
    return blockSize && blockSize <= kMaxBlock && maxLpc <= kMaxHistory &&
           meanCount <= kMaxHistory && skip <= 1024 * 1024;
}

void readSkippedBytes(RiceReader& reader, unsigned version, unsigned skip,
                      std::vector<byte>& output) {
    for (unsigned i = 0; i < skip; ++i)
        appendDecodedByte(output, byte(reader.integer(7, version)));
}

ShortenHeader readHeader(Native::ReadStream& stream, RiceReader& reader, byte& flags,
                         std::vector<byte>& output) {
    byte header[5];
    if (stream.read(header, sizeof(header)) != sizeof(header) || memcmp(header, "ajkg", 4) != 0 ||
        header[4] > 3)
        throw std::runtime_error("Unsupported Shorten header");
    const unsigned version = header[4];
    const unsigned type = reader.integer(4, version);
    if (type < 1 || type > 6)
        throw std::runtime_error("Unsupported Shorten PCM type");
    const bool wide = type >= 3;
    const bool unsignedPcm = type == 2 || type == 4 || type == 6;
    flags = (wide ? Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN : 0) |
            (unsignedPcm ? Audio::FLAG_UNSIGNED : 0);
    const unsigned channels = reader.integer(0, version);
    if (channels != 1 && channels != 2)
        throw std::runtime_error("Unsupported Shorten channel count");
    if (channels == 2)
        flags |= Audio::FLAG_STEREO;
    unsigned blockSize = 256, maxLpc = 0, meanCount = 0;
    if (version) {
        blockSize = reader.integer(8, version);
        maxLpc = reader.integer(2, version);
        meanCount = reader.integer(0, version);
        const unsigned skip = reader.integer(1, version);
        if (!validDimensions(blockSize, maxLpc, meanCount, skip))
            throw std::runtime_error("Invalid Shorten buffer dimensions");
        readSkippedBytes(reader, version, skip, output);
	}
    return {version, wide, unsignedPcm, channels, blockSize, maxLpc, meanCount};
}

unsigned readSampleShift(RiceReader& reader) {
    const unsigned shift = reader.rice(2);
    if (shift > 32)
        throw std::runtime_error("Invalid Shorten sample shift");
    return shift;
}

void resizeSampleBlocks(std::array<std::vector<int32>, 2>& buffer, unsigned channels,
                        unsigned capacity) {
    for (unsigned channel = 0; channel < channels; ++channel)
        buffer[channel].resize(capacity);
}

std::vector<byte> decode(Native::ReadStream& stream, byte& flags) {
    std::vector<byte> output;
    RiceReader reader(stream);
    auto [version, wide, unsignedPcm, channels, blockSize, maxLpc, meanCount] =
        readHeader(stream, reader, flags, output);
	const unsigned wrap = std::max(3u, maxLpc);
    const int32 initialOffset = unsignedPcm ? (wide ? 32768 : 128) : 0;
    std::array<std::vector<int32>, 2> buffer, offsets;
    resizeSampleBlocks(buffer, channels, wrap + blockSize);
    for (unsigned channel = 0; channel < channels; ++channel)
        offsets[channel].assign(std::max(1u, meanCount), initialOffset);
    unsigned channel = 0, shift = 0;
    for (;;) {
        const unsigned command = reader.rice(2);
        switch (command) {
        case 4: // Quit.
            if (channel || output.empty())
                throw std::runtime_error("Incomplete Shorten audio block");
            return output;
        case 5: // Block size.
            blockSize = readBlockSize(reader, blockSize, version, channel);
            resizeSampleBlocks(buffer, channels, wrap + blockSize);
            continue;
        case 6: // Bit shift.
            shift = readSampleShift(reader);
            continue;
        case 9: // Verbatim bytes in raw SAGA2 streams.
            readVerbatimBytes(reader, output);
            continue;
        default:
            break;
        }
        if (command > 8)
            throw std::runtime_error("Unknown Shorten command");
		const int energy = residualEnergy(reader, command, version);
		auto& data = buffer[channel];
        auto& offset = offsets[channel];
		const int64 center = predictorCenter(offset, {meanCount, version, blockSize, wrap, shift});
		decodePredictor(reader, data, {command, version, maxLpc, wrap, blockSize, energy, center});
		retainPredictorHistory(data, offset, {meanCount, version, blockSize, wrap, shift});
		if (++channel == channels) {
			appendPcmBlock(output, buffer, {channels, wrap, blockSize, wide, unsignedPcm});
			channel = 0;
		}
	}
}
} // namespace

byte* loadShortenFromStream(Native::ReadStream& stream, int& size, int& rate, byte& flags) {
    size = 0;
    rate = 22050;
    flags = 0;
    try {
        auto pcm = decode(stream, flags);
        auto* result = static_cast<byte*>(std::malloc(pcm.size()));
        if (!result)
            throw std::bad_alloc();
        memcpy(result, pcm.data(), pcm.size());
        size = int(pcm.size());
        return result;
    } catch (const std::exception& e) {
        flags = 0;
        warning("Cannot decode voice: %s", e.what());
        return nullptr;
    }
}

Audio::AudioStream* makeShortenStream(Native::SeekableReadStream& stream) {
    int size, rate;
    byte flags;
    byte* data = loadShortenFromStream(stream, size, rate, flags);
    return data ? Audio::makeRawStream(data, size, rate, flags) : nullptr;
}
} // namespace Saga2
