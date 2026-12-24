#include "FullScreen.hlsli"

// 画面全体を覆う三角形の頂点
static const uint32_t kNumVertex = 3;
static const float32_t4 kPositions[kNumVertex] =
{
    { -1.0f, 1.0f, 0.0f, 1.0f },    // 左上
    { 3.0f, 1.0f, 0.0f, 1.0f },     // 右上
    { -1.0f, -3.0f, 0.0f, 1.0f },   // 左下
};

// 各頂点に対応するUV
static const float32_t2 kTexcoords[kNumVertex] =
{
    { 0.0f, 0.0f }, // 左上
    { 2.0f, 0.0f }, // 右上
    { 0.0f, 2.0f }, // 左下
};
VertexShaderOutput main(uint32_t vertexId : SV_VertexID)
{
    VertexShaderOutput output;
    output.position = kPositions[vertexId];
    output.texcoord = kTexcoords[vertexId];
    return output;
}