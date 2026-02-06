#include <iostream>
#include <functional>
#include <filesystem>
#include "image/file.hpp"
#include "image/image_reader.hpp"
#include "image/rgb_encoder.hpp"
#include "image/rgb_decoder.hpp"
#include "image/i420_encoder.hpp"
#include "image/i420_decoder.hpp"
#include "image/hevc_encoder.hpp"
#include "image/hevc_decoder.hpp"
#include "image/image_saver.hpp"

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "Usage: %s <file_path>\n", argv[0]);
        return 1;
    }

    Image::ImageReader imageReader;
    Image::File inputFile(argv[1]);
    std::expected<Image::ByteImage, Error::Error> inputByteImageResult = imageReader.read(inputFile);
    if (!inputByteImageResult.has_value()) {
        std::cerr << inputByteImageResult.error().toString();
        return 1;
    }

    Image::ByteImage inputByteImage = inputByteImageResult.value();

    Image::RgbEncoder rgbEncoder(inputByteImage);
    std::expected<Image::RgbImage, Error::Error> imageResult = rgbEncoder.encode();
    if (!imageResult.has_value()) {
        std::cerr << imageResult.error().toString();
        return 1;
    }

    Image::I420Encoder i420Encoder(imageResult.value());
    std::expected<Image::I420Image, Error::Error> i420ImageResult = i420Encoder.encode();
    if (!i420ImageResult.has_value()) {
        std::cerr << i420ImageResult.error().toString();
        return 1;
    }

    Image::EncoderSettings encoderSettings;
    Image::HevcEncoder hevcEncoder(encoderSettings);
    std::expected<std::vector<uint8_t>, Error::Error> hevcBytesResult = hevcEncoder.encodeToHevcBytes(i420ImageResult.value());
    if (!hevcBytesResult.has_value()) {
        std::cerr << hevcBytesResult.error().toString();
        return 1;
    }

    Image::DecoderSettings decoderSettings;
    Image::HevcDecoder hevcDecoder(decoderSettings);
    std::expected<std::reference_wrapper<Image::I420Image>, Error::Error> decodedI420Result = hevcDecoder.decode(hevcBytesResult.value());
    if (!decodedI420Result.has_value()) {
        std::cerr << decodedI420Result.error().toString();
        return 1;
    }

    Image::I420Decoder i420Decoder(decodedI420Result.value().get());
    std::expected<Image::RgbImage, Error::Error> decodedImageResult = i420Decoder.decode();
    if (!decodedImageResult.has_value()) {
        std::cerr << decodedImageResult.error().toString();
        return 1;
    }

    Image::RgbDecoder rgbDecoder(decodedImageResult.value(), inputByteImage.extension);
    std::expected<Image::ByteImage, Error::Error> outputByteImageResult = rgbDecoder.decode();
    if (!outputByteImageResult.has_value()) {
        std::cerr << outputByteImageResult.error().toString();
        return 1;
    }

    Image::ImageSaver imageSaver(outputByteImageResult.value());
    const std::filesystem::path outputPath =
        std::filesystem::path(PROJECT_ROOT_DIR) /
        ("decoded_output" + outputByteImageResult.value().extension);

    std::expected<void, Error::Error> saveResult = imageSaver.save(outputPath.string());
    if (!saveResult.has_value()) {
        std::cerr << saveResult.error().toString();
        return 1;
    }

    return 0;
}
