; The rooms: the chart and the quadrant. The chart's kernel is entered through
; the fixed slice (CkKern), since it runs from the RAM banks.
RoomSlice  .byte SL_CHART, SL_QUAD
RoomInitLo .byte <(ChartInit-1), <(QuadInit-1)
RoomInitHi .byte >(ChartInit-1), >(QuadInit-1)
RoomWorkLo .byte <(ChartWork-1), <(QuadWork-1)
RoomWorkHi .byte >(ChartWork-1), >(QuadWork-1)
RoomKernLo .byte <(CkKern-1), <(QuadKern-1)
RoomKernHi .byte >(CkKern-1), >(QuadKern-1)
