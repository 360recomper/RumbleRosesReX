// Inverted cells cover every internal edge and no original boundary.
float4 main(uint id : SV_PrimitiveID) : SV_Target {
#ifdef DIVISIONS
    if (id % (DIVISIONS * DIVISIONS) >= DIVISIONS * (DIVISIONS + 1) / 2)
        return float4(0, 1, 0.04, 1);
#endif
    return float4(1, 1, 1, 1);
}
