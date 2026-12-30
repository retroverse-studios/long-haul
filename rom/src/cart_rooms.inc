; The rooms: chart (0), quadrant (1), orbit (2), port (3), title (4), bridge (5), card (6), scene (7),
; the rings (8), how to play (9), the report's code (10).
; The chart's kernel is entered through the fixed slice (CkKern), since it runs from RAM.
RoomSlice  .byte SL_CHART, SL_QUAD, SL_ORBIT, SL_PORT, SL_TITLE, SL_BRIDGE, SL_CARD, SL_SCENE, SL_JUMP, SL_HOW, SL_CODE
RoomInitLo .byte <(ChartInit-1), <(QuadInit-1), <(OrbitInit-1), <(PortInit-1), <(TitleInit-1), <(BridgeInit-1), <(CardInit-1), <(SceneInit-1), <(RingInit-1), <(HowInit-1), <(CodeInit-1)
RoomInitHi .byte >(ChartInit-1), >(QuadInit-1), >(OrbitInit-1), >(PortInit-1), >(TitleInit-1), >(BridgeInit-1), >(CardInit-1), >(SceneInit-1), >(RingInit-1), >(HowInit-1), >(CodeInit-1)
RoomWorkLo .byte <(ChartWork-1), <(QuadWork-1), <(OrbitWork-1), <(PortWork-1), <(TitleWork-1), <(BridgeWork-1), <(CardWork-1), <(SceneWork-1), <(RingWork-1), <(HowWork-1), <(CodeWork-1)
RoomWorkHi .byte >(ChartWork-1), >(QuadWork-1), >(OrbitWork-1), >(PortWork-1), >(TitleWork-1), >(BridgeWork-1), >(CardWork-1), >(SceneWork-1), >(RingWork-1), >(HowWork-1), >(CodeWork-1)
RoomKernLo .byte <(CkKern-1), <(QuadKern-1), <(OrbitKern-1), 0, 0, 0, 0, 0, <(RingKern-1), <(HowKernel-1), <(CodeKern-1)
RoomKernHi .byte >(CkKern-1), >(QuadKern-1), >(OrbitKern-1), 0, 0, 0, 0, 0, >(RingKern-1), >(HowKernel-1), >(CodeKern-1)
