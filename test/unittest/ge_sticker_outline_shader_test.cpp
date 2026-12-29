/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <gtest/gtest.h>
#include <vector>

#include "draw/surface.h"
#include "ge_sticker_outline_shader.h"
#include "image/bitmap.h"
#include "render_context/render_context.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace GraphicsEffectEngine {

using namespace Rosen;

class GEStickerOutlineShaderTest : public testing::Test {
public:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}
    void SetUp() override;
    void TearDown() override {}

    std::shared_ptr<Drawing::Image> CreateImage(int width, int height);
    std::shared_ptr<Drawing::Image> CreateAlphaBandImage(int width, int height);
    std::shared_ptr<Drawing::Canvas> CreateGpuCanvas();
    std::shared_ptr<Drawing::Image> image50x50_ { nullptr };
    std::shared_ptr<Drawing::Image> image100x100_ { nullptr };
    std::shared_ptr<RenderContext> renderContext_ { nullptr };
    std::shared_ptr<Drawing::Surface> gpuSurface_ { nullptr };
    static constexpr size_t rgbaBytesPerPixel = 4;
    static constexpr size_t alphaOffset = 3;
    static constexpr int32_t smallImageSize = 50;
    static constexpr int32_t largeImageSize = 100;
};

void GEStickerOutlineShaderTest::SetUp()
{
    image50x50_ = CreateImage(smallImageSize, smallImageSize);
    image100x100_ = CreateImage(largeImageSize, largeImageSize);
    EXPECT_NE(image50x50_, nullptr);
    EXPECT_NE(image100x100_, nullptr);
}

std::shared_ptr<Drawing::Image> GEStickerOutlineShaderTest::CreateImage(int width, int height)
{
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_PREMUL };
    bmp.Build(width, height, format);
    bmp.ClearWithColor(Drawing::Color::COLOR_BLUE);
    return bmp.MakeImage();
}

std::shared_ptr<Drawing::Image> GEStickerOutlineShaderTest::CreateAlphaBandImage(int width, int height)
{
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_PREMUL };
    bmp.Build(width, height, format);
    bmp.ClearWithColor(Drawing::Color::COLOR_TRANSPARENT);
    auto pixels = static_cast<uint8_t*>(bmp.GetPixels());
    if (pixels == nullptr) {
        return nullptr;
    }
    static constexpr uint8_t bandAlphas[] = { 0, 13, 25, 26, 255 };
    constexpr int bandCount = sizeof(bandAlphas) / sizeof(bandAlphas[0]);
    const int bandWidth = width / bandCount;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int band = bandWidth > 0 ? std::min(x / bandWidth, bandCount - 1) : x;
            const size_t offset = (static_cast<size_t>(y) * width + x) * rgbaBytesPerPixel;
            pixels[offset + alphaOffset] = bandAlphas[band];
        }
    }
    return bmp.MakeImage();
}

std::shared_ptr<Drawing::Canvas> GEStickerOutlineShaderTest::CreateGpuCanvas()
{
    renderContext_ = RenderContext::Create();
    if (renderContext_ == nullptr) {
        return nullptr;
    }
    renderContext_->Init();
    renderContext_->SetUpGpuContext();
    auto context = renderContext_->GetSharedDrGPUContext();
    if (context == nullptr) {
        return nullptr;
    }
    Drawing::ImageInfo surfaceInfo { 1, 1, Drawing::ColorType::COLORTYPE_RGBA_8888,
        Drawing::AlphaType::ALPHATYPE_OPAQUE };
    gpuSurface_ = Drawing::Surface::MakeRenderTarget(context.get(), false, surfaceInfo);
    if (gpuSurface_ == nullptr) {
        return nullptr;
    }
    return gpuSurface_->GetCanvas();
}

/**
 * @tc.name: CalStickerHash_001
 * @tc.desc: Verify CalStickerHash for null, consistency, different spreadFactor and different images
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalStickerHash_001, TestSize.Level1)
{
    // null returns 0
    EXPECT_EQ(GEStickerOutlineShader::CalStickerHash(nullptr, 64), 0u);

    // same input produces same non-zero hash
    auto hash1 = GEStickerOutlineShader::CalStickerHash(image50x50_, 64);
    auto hash2 = GEStickerOutlineShader::CalStickerHash(image50x50_, 64);
    EXPECT_EQ(hash1, hash2);
    EXPECT_NE(hash1, 0u);

    // different spreadFactor produces different hash
    auto hash64 = GEStickerOutlineShader::CalStickerHash(image50x50_, 64);
    auto hash128 = GEStickerOutlineShader::CalStickerHash(image50x50_, 128);
    EXPECT_NE(hash64, hash128);

    // different images produce different hash
    auto hash50 = GEStickerOutlineShader::CalStickerHash(image50x50_, 64);
    auto hash100 = GEStickerOutlineShader::CalStickerHash(image100x100_, 64);
    EXPECT_NE(hash50, hash100);
}

/**
 * @tc.name: CalSdfSpreadFactor_001
 * @tc.desc: Verify CalSdfSpreadFactor returns minimum 1 for zero input
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalSdfSpreadFactor_001, TestSize.Level1)
{
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(0.0f), 1);
}

/**
 * @tc.name: CalSdfSpreadFactor_002
 * @tc.desc: Verify CalSdfSpreadFactor returns 1 for negative input
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalSdfSpreadFactor_002, TestSize.Level1)
{
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(-10.0f), 1);
}

/**
 * @tc.name: CalSdfSpreadFactor_003
 * @tc.desc: Verify CalSdfSpreadFactor returns correct power of 2 for normal input
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalSdfSpreadFactor_003, TestSize.Level1)
{
    // requiredRangePx=40: quarterResRange=10, ceil(10)=10, spread: 1->2->4->8->16
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(40.0f), 16);
    // requiredRangePx=8: quarterResRange=2, ceil(2)=2, spread: 1->2
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(8.0f), 2);
    // requiredRangePx=9: quarterResRange=2.25, ceil(2.25)=3, spread: 1->2->4
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(9.0f), 4);
}

/**
 * @tc.name: CalSdfSpreadFactor_004
 * @tc.desc: Verify CalSdfSpreadFactor clamps to MAX_SPREAD_FACTOR for large input
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalSdfSpreadFactor_004, TestSize.Level1)
{
    // 1e20 would overflow int without clamp; should return 1024
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(1e20f), 1024);
    // 4096: quarterResRange=1024, exactly at boundary
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(4096.0f), 1024);
    // 4097: quarterResRange=1024.25, clamped to 1024
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(4097.0f), 1024);
}

/**
 * @tc.name: CalSdfSpreadFactor_005
 * @tc.desc: Verify CalSdfSpreadFactor handles infinity and NaN safely
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalSdfSpreadFactor_005, TestSize.Level1)
{
    // Infinity: max(inf, 0)=inf, inf/4=inf, min(inf, 1024)=1024
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(
        std::numeric_limits<float>::infinity()), 1024);
    // NaN: max(NaN, 0) is implementation-defined, should not crash
    auto result = GEStickerOutlineShader::CalSdfSpreadFactor(
        std::numeric_limits<float>::quiet_NaN());
    EXPECT_GE(result, 1);
    EXPECT_LE(result, 1024);
}

/**
 * @tc.name: CalSdfRequiredRangeKeepsMargin
 * @tc.desc: Verify CalSdfRequiredRange keeps the decodable SDF range beyond the effect range at a spread boundary
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, CalSdfRequiredRangeKeepsMargin, TestSize.Level1)
{
    EXPECT_FLOAT_EQ(GEStickerOutlineShader::CalSdfRequiredRange(0.0f), 8.0f);
    EXPECT_FLOAT_EQ(GEStickerOutlineShader::CalSdfRequiredRange(24.0f), 32.0f);
    // A 24px outline still resolves its anti-aliased edge when the spread factor switches from 8 to 16
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(GEStickerOutlineShader::CalSdfRequiredRange(24.0f)), 8);
    EXPECT_EQ(GEStickerOutlineShader::CalSdfSpreadFactor(GEStickerOutlineShader::CalSdfRequiredRange(24.5f)), 16);
}

/**
 * @tc.name: MakeDecodedStickerSDFImageZeroSize
 * @tc.desc: Verify MakeDecodedStickerSDFImage returns nullptr for null and zero-size sdfImage
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeDecodedStickerSDFImageZeroSize, TestSize.Level1)
{
    Drawing::Canvas canvas;
    auto stickerInfo = image50x50_->GetImageInfo();

    // Null sdfImage
    EXPECT_EQ(GEStickerOutlineShader::MakeDecodedStickerSDFImage(
        canvas, nullptr, stickerInfo, 4.0f), nullptr);

    // Zero-width sdfImage
    auto zeroWidth = CreateImage(0, smallImageSize);
    if (zeroWidth != nullptr) {
        EXPECT_EQ(GEStickerOutlineShader::MakeDecodedStickerSDFImage(
            canvas, zeroWidth, stickerInfo, 4.0f), nullptr);
    }

    // Zero-height sdfImage
    auto zeroHeight = CreateImage(smallImageSize, 0);
    if (zeroHeight != nullptr) {
        EXPECT_EQ(GEStickerOutlineShader::MakeDecodedStickerSDFImage(
            canvas, zeroHeight, stickerInfo, 4.0f), nullptr);
    }
}

/**
 * @tc.name: MakeStickerSDFImageZeroSizeSticker
 * @tc.desc: Verify MakeStickerSDFImage returns nullptr for a null or zero-size sticker
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeStickerSDFImageZeroSizeSticker, TestSize.Level1)
{
    Drawing::Canvas canvas;
    auto emptySticker = std::make_shared<Drawing::Image>();
    ASSERT_NE(emptySticker, nullptr);
    EXPECT_EQ(emptySticker->GetWidth(), 0);
    EXPECT_EQ(emptySticker->GetHeight(), 0);

    // Null sticker
    EXPECT_EQ(GEStickerOutlineShader::MakeStickerSDFImage(canvas, nullptr), nullptr);
    // 0x0 sticker
    EXPECT_EQ(GEStickerOutlineShader::MakeStickerSDFImage(canvas, emptySticker), nullptr);

    // Zero-width sticker
    auto zeroWidth = CreateImage(0, smallImageSize);
    if (zeroWidth != nullptr) {
        EXPECT_EQ(GEStickerOutlineShader::MakeStickerSDFImage(canvas, zeroWidth), nullptr);
    }

    // Zero-height sticker
    auto zeroHeight = CreateImage(smallImageSize, 0);
    if (zeroHeight != nullptr) {
        EXPECT_EQ(GEStickerOutlineShader::MakeStickerSDFImage(canvas, zeroHeight), nullptr);
    }
}

/**
 * @tc.name: MakeOutlineCardShaderZeroSizeImage
 * @tc.desc: Verify MakeOutlineCardShader returns nullptr when the source or decoded SDF image has a zero dimension
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeOutlineCardShaderZeroSizeImage, TestSize.Level1)
{
    const Drawing::Rect rect(0.0f, 0.0f, static_cast<float>(largeImageSize), static_cast<float>(largeImageSize));
    const Vector2f lightDir(0.5f, 0.5f);
    const Vector4f shadowColor(0.0f, 0.0f, 0.0f, 0.2f);
    constexpr float outlineWidth = 4.0f;
    constexpr float shadowRadius = 8.0f;
    constexpr float shadowDistance = 4.0f;
    auto makeCardShader = [rect, lightDir, shadowColor, outlineWidth, shadowRadius, shadowDistance](
                              const std::shared_ptr<Drawing::Image>& srcImage,
                              const std::shared_ptr<Drawing::Image>& decodedSdfImage) {
        return GEStickerOutlineShader::MakeOutlineCardShader(
            srcImage, decodedSdfImage, rect, outlineWidth, lightDir, shadowColor, shadowRadius, shadowDistance);
    };

    // Valid images compose a shader even without a GPU context
    EXPECT_NE(makeCardShader(image50x50_, image100x100_), nullptr);

    auto emptyImage = std::make_shared<Drawing::Image>();
    ASSERT_NE(emptyImage, nullptr);
    // 0x0 source image
    EXPECT_EQ(makeCardShader(emptyImage, image100x100_), nullptr);
    // 0x0 decoded SDF image
    EXPECT_EQ(makeCardShader(image50x50_, emptyImage), nullptr);

    // Zero-width source image
    auto zeroWidth = CreateImage(0, smallImageSize);
    if (zeroWidth != nullptr) {
        EXPECT_EQ(makeCardShader(zeroWidth, image100x100_), nullptr);
    }

    // Zero-height decoded SDF image
    auto zeroHeight = CreateImage(largeImageSize, 0);
    if (zeroHeight != nullptr) {
        EXPECT_EQ(makeCardShader(image50x50_, zeroHeight), nullptr);
    }
}

/**
 * @tc.name: MakeBinarizedStickerAlphaImageNullSticker
 * @tc.desc: Verify MakeBinarizedStickerAlphaImage returns nullptr for a null sticker
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeBinarizedStickerAlphaImageNullSticker, TestSize.Level1)
{
    Drawing::Canvas canvas;
    auto defaultMask = GEStickerOutlineShader::MakeBinarizedStickerAlphaImage(canvas, nullptr);
    EXPECT_EQ(defaultMask, nullptr);
    constexpr float customThreshold = 0.5f;
    auto customMask = GEStickerOutlineShader::MakeBinarizedStickerAlphaImage(canvas, nullptr, customThreshold);
    EXPECT_EQ(customMask, nullptr);
}

/**
 * @tc.name: MakeBinarizedStickerAlphaImageZeroSizeSticker
 * @tc.desc: Verify MakeBinarizedStickerAlphaImage returns nullptr for zero-width, zero-height and 0x0 stickers
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeBinarizedStickerAlphaImageZeroSizeSticker, TestSize.Level1)
{
    Drawing::Canvas canvas;
    // DDGR rejects zero-sized bitmaps before MakeImage can construct an image.
    auto emptySticker = std::make_shared<Drawing::Image>();
    ASSERT_EQ(emptySticker->GetWidth(), 0);
    ASSERT_EQ(emptySticker->GetHeight(), 0);
    EXPECT_EQ(GEStickerOutlineShader::MakeBinarizedStickerAlphaImage(canvas, emptySticker), nullptr);
    EXPECT_FALSE(GEStickerOutlineShader::IsValidStickerSize(0, smallImageSize));
    EXPECT_FALSE(GEStickerOutlineShader::IsValidStickerSize(smallImageSize, 0));
    EXPECT_TRUE(GEStickerOutlineShader::IsValidStickerSize(1, 1));
}

/**
 * @tc.name: RenderBinarizedStickerAlphaNullEffect
 * @tc.desc: Reject a failed runtime effect before constructing the shader builder
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, RenderBinarizedStickerAlphaNullEffect, TestSize.Level1)
{
    Drawing::Canvas canvas;
    ASSERT_NE(image50x50_, nullptr);
    constexpr float threshold = GEStickerOutlineShader::STICKER_ALPHA_BINARIZE_THRESHOLD;
    auto mask = GEStickerOutlineShader::RenderBinarizedStickerAlpha(canvas, *image50x50_, threshold, nullptr);
    EXPECT_EQ(mask, nullptr);
}

/**
 * @tc.name: MakeBinarizedStickerAlphaImageWithoutGPUContext
 * @tc.desc: Verify MakeBinarizedStickerAlphaImage returns nullptr when the canvas has no GPU context
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeBinarizedStickerAlphaImageWithoutGPUContext, TestSize.Level1)
{
    Drawing::Canvas canvas;
    ASSERT_EQ(canvas.GetGPUContext(), nullptr);
    ASSERT_NE(image50x50_, nullptr);
    auto mask = GEStickerOutlineShader::MakeBinarizedStickerAlphaImage(canvas, image50x50_);
    EXPECT_EQ(mask, nullptr);
}

/**
 * @tc.name: MakeBinarizedStickerAlphaImageBinarizesAlpha
 * @tc.desc: Verify MakeBinarizedStickerAlphaImage keeps the sticker size and binarizes alpha by the default threshold
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeBinarizedStickerAlphaImageBinarizesAlpha, TestSize.Level1)
{
    auto gpuCanvas = CreateGpuCanvas();
    if (gpuCanvas == nullptr) {
        GTEST_LOG_(INFO) << "GEStickerOutlineShaderTest gpu canvas is unavailable";
        return;
    }

    constexpr int32_t size = 30;
    auto sticker = CreateAlphaBandImage(size, size);
    ASSERT_NE(sticker, nullptr);

    auto result = GEStickerOutlineShader::MakeBinarizedStickerAlphaImage(*gpuCanvas, sticker);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), size);
    EXPECT_EQ(result->GetHeight(), size);

    constexpr size_t rowBytes = static_cast<size_t>(size) * rgbaBytesPerPixel;
    std::vector<uint8_t> pixels(rowBytes * size, 0);
    Drawing::ImageInfo readInfo(
        size, size, Drawing::ColorType::COLORTYPE_RGBA_8888, Drawing::AlphaType::ALPHATYPE_PREMUL);
    ASSERT_TRUE(result->ReadPixels(readInfo, pixels.data(), rowBytes, 0, 0));

    constexpr int32_t midY = size / 2;
    auto alphaAt = [&pixels](int32_t x) {
        return pixels[midY * rowBytes + x * rgbaBytesPerPixel + alphaOffset];
    };
    // Sample the center of each six-pixel band, including both sides of the 0.1 threshold.
    EXPECT_EQ(alphaAt(3), 0);
    EXPECT_EQ(alphaAt(9), 0);
    EXPECT_EQ(alphaAt(15), 0);   // 25 / 255
    EXPECT_EQ(alphaAt(21), 255); // 26 / 255
    EXPECT_EQ(alphaAt(27), 255);
    for (size_t i = alphaOffset; i < pixels.size(); i += rgbaBytesPerPixel) {
        EXPECT_TRUE(pixels[i] == 0 || pixels[i] == 255);
    }
}

/**
 * @tc.name: StickerAlphaBinarizeThresholdDefault
 * @tc.desc: Verify the binarize threshold keeps the design-given default value
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, StickerAlphaBinarizeThresholdDefault, TestSize.Level1)
{
    constexpr float threshold = GEStickerOutlineShader::STICKER_ALPHA_BINARIZE_THRESHOLD;
    constexpr float lastTransparentAlpha = 25.0f / 255.0f;
    constexpr float firstOpaqueAlpha = 26.0f / 255.0f;
    EXPECT_FLOAT_EQ(threshold, 0.1f);
    EXPECT_LT(lastTransparentAlpha, threshold);
    EXPECT_GT(firstOpaqueAlpha, threshold);
}

/**
 * @tc.name: MakeStickerSDFImageNullSticker
 * @tc.desc: Verify MakeStickerSDFImage returns nullptr for a null sticker
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeStickerSDFImageNullSticker, TestSize.Level1)
{
    Drawing::Canvas canvas;
    auto defaultSdf = GEStickerOutlineShader::MakeStickerSDFImage(canvas, nullptr);
    EXPECT_EQ(defaultSdf, nullptr);
    constexpr float requiredRangePx = 16.0f;
    auto customSdf = GEStickerOutlineShader::MakeStickerSDFImage(canvas, nullptr, requiredRangePx);
    EXPECT_EQ(customSdf, nullptr);
}

/**
 * @tc.name: MakeStickerSDFImageWithoutGPUContext
 * @tc.desc: Verify MakeStickerSDFImage returns nullptr when binarization fails on a canvas without GPU context
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeStickerSDFImageWithoutGPUContext, TestSize.Level1)
{
    Drawing::Canvas canvas;
    ASSERT_EQ(canvas.GetGPUContext(), nullptr);

    ASSERT_NE(image50x50_, nullptr);
    auto sdf = GEStickerOutlineShader::MakeStickerSDFImage(canvas, image50x50_, 16.0f);
    EXPECT_EQ(sdf, nullptr);
}

/**
 * @tc.name: MakeStickerSDFImageReturnsDownsampledSdf
 * @tc.desc: Verify MakeStickerSDFImage generates a 1/4-resolution SDF from the sticker on a GPU canvas
 * @tc.type: FUNC
 */
HWTEST_F(GEStickerOutlineShaderTest, MakeStickerSDFImageReturnsDownsampledSdf, TestSize.Level1)
{
    auto gpuCanvas = CreateGpuCanvas();
    if (gpuCanvas == nullptr) {
        GTEST_LOG_(INFO) << "GEStickerOutlineShaderTest gpu canvas is unavailable";
        return;
    }

    auto result = GEStickerOutlineShader::MakeStickerSDFImage(*gpuCanvas, image50x50_, 16.0f);
    ASSERT_NE(result, nullptr);
    constexpr int32_t downsampledSize = 13;
    EXPECT_EQ(result->GetWidth(), downsampledSize);
    EXPECT_EQ(result->GetHeight(), downsampledSize);
}

} // namespace GraphicsEffectEngine
} // namespace OHOS
