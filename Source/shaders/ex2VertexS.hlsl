struct VSOut
{
    float4 pos : SV_POSITION;
    float3 color : MY_COLOR;
};

VSOut main(float3 pos : MY_POSITION, float3 color : MY_COLOR)
{
    VSOut o;
    o.pos = float4(pos, 1.0);
    o.color = color;
    return o;
}