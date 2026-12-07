float4 main(float3 color : MY_COLOR) : SV_TARGET
{
    return float4(color, 1.0);
}