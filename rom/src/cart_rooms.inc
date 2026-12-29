; The rooms: chart (0), quadrant (1), orbit (2), port (3), title (4), bridge (5), card (6), scene (7).
; The chart's kernel is entered through the fixed slice (CkKern), since it runs from RAM.
RoomSlice  .byte SL_CHART, SL_QUAD, SL_ORBIT, SL_PORT, SL_TITLE, SL_BRIDGE, SL_CARD, SL_SCENE
RoomInitLo .byte <(ChartInit-1), <(QuadInit-1), <(OrbitInit-1), <(PortInit-1), <(TitleInit-1), <(BridgeInit-1), <(CardInit-1), <(SceneInit-1)
RoomInitHi .byte >(ChartInit-1), >(QuadInit-1), >(OrbitInit-1), >(PortInit-1), >(TitleInit-1), >(BridgeInit-1), >(CardInit-1), >(SceneInit-1)
RoomWorkLo .byte <(ChartWork-1), <(QuadWork-1), <(OrbitWork-1), <(PortWork-1), <(TitleWork-1), <(BridgeWork-1), <(CardWork-1), <(SceneWork-1)
RoomWorkHi .byte >(ChartWork-1), >(QuadWork-1), >(OrbitWork-1), >(PortWork-1), >(TitleWork-1), >(BridgeWork-1), >(CardWork-1), >(SceneWork-1)
RoomKernLo .byte <(CkKern-1), <(QuadKern-1), <(OrbitKern-1), 0, 0, 0, 0, 0
RoomKernHi .byte >(CkKern-1), >(QuadKern-1), >(OrbitKern-1), 0, 0, 0, 0, 0
