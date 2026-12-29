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
#ifndef GRAPHICS_EFFECT_STICKER_HALFTONE_SHADER_H
#define GRAPHICS_EFFECT_STICKER_HALFTONE_SHADER_H

#include "ge_filter_type_info.h"
#include "ge_shader.h"
#include "image/image.h"

namespace OHOS {
namespace Rosen {

class GE_EXPORT GEStickerHalftoneShader : public GEShader {
public:
    explicit GEStickerHalftoneShader(const Drawing::GEStickerHalftoneShaderParams& params)  : params_(params) {}
    GEStickerHalftoneShader(const GEStickerHalftoneShader&) = delete;
    GEStickerHalftoneShader& operator=(const GEStickerHalftoneShader&) = delete;
    GEStickerHalftoneShader(GEStickerHalftoneShader&&) = delete;
    GEStickerHalftoneShader& operator=(GEStickerHalftoneShader&&) = delete;
    ~GEStickerHalftoneShader() override = default;

    DECLARE_GEFILTER_TYPEFUNC(GEStickerHalftoneShader, Drawing::GEStickerHalftoneShaderParams);

    void MakeDrawingShader(const Drawing::Rect& rect, float progress) override {}
    void MakeDrawingShader(Drawing::Canvas& canvas, const Drawing::Rect& rect, float progress) override;

protected:
    void Preprocess(Drawing::Canvas& canvas, const Drawing::Rect& rect) override;

private:
    Drawing::GEStickerHalftoneShaderParams params_;
    std::shared_ptr<Drawing::Image> decodedSdfImage_ = nullptr;
};
} // namespace Rosen
} // namespace OHOS
#endif // GRAPHICS_EFFECT_STICKER_HALFTONE_SHADER_H
