// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Uses every public name of GripKernel, so a name that is lost or changed does not compile.
import GripKernel;

ConstantBuffer<GripTile> tile;
RWTexture2D<float4> destination;
Texture2D<float4> source;

struct Values
{
    float4 levels[10];
};
ConstantBuffer<Values> values;

[shader("compute")]
[numthreads(8, 8, 1)]
void fxGripKernel(uint3 id: SV_DispatchThreadID)
{
    if (!gripInsideTile(tile, id.xy) || any(gripTileSize(tile) == uint2(0)))
    {
        return;
    }
    float2 pixel = gripImagePixel(tile, id.xy);
    GripTileMap map = tile.textures[kGripTextureMapLimit - 1];
    float cover = gripRect(pixel, float2(0.0), float2(4.0)) * gripEllipse(pixel, float2(2.0), float2(2.0, 1.0)) * gripCircle(pixel, float2(2.0), 1.0);
    float4 color = gripPremultiplied(gripLevels(gripStraight(gripSampleCubic(source, gripTexCoord(tile, 0, pixel))), values.levels));
    float flags = float(tile.reserved & kGripTileRowsAscend) + float(tile.textureCount) + tile.pixelScale.x + tile.imageBounds.x + tile.destinationBounds.x;
    destination[id.xy] = color * cover + map.u + map.v + float4(gripImageCoord(tile, pixel), flags, 1.0);
}
