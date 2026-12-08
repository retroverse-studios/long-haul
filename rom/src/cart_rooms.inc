; The rooms: the chart and the quadrant. The chart's kernel is entered through
; the fixed slice (CkKern), since it runs from the RAM banks.
RoomSlice  .byte SL_CHART, SL_QUAD, SL_ORBIT, SL_PORT
RoomInitLo .byte <(ChartInit-1), <(QuadInit-1), <(OrbitInit-1), <(PortInit-1)
RoomInitHi .byte >(ChartInit-1), >(QuadInit-1), >(OrbitInit-1), >(PortInit-1)
RoomWorkLo .byte <(ChartWork-1), <(QuadWork-1), <(OrbitWork-1), <(PortWork-1)
RoomWorkHi .byte >(ChartWork-1), >(QuadWork-1), >(OrbitWork-1), >(PortWork-1)
RoomKernLo .byte <(CkKern-1), <(QuadKern-1), <(OrbitKern-1), 0
RoomKernHi .byte >(CkKern-1), >(QuadKern-1), >(OrbitKern-1), 0
