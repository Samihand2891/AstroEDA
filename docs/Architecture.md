| Phase | Build | Reference tool |
| --- | --- | --- |
| 1 | Verilog lexer, parser and AST | Yosys |
| 2 | Elaboration and graph-based intermediate representation | Yosys |
| 3 | Logic synthesis and optimization | Yosys + ABC |
| 4 | Liberty parser and technology mapping | ABC |
| 5 | Formal equivalence checking | Yosys SAT |
| 6 | Static timing analysis | OpenSTA |
| 7 | LEF/DEF parser and floorplanning | OpenROAD |
| 8 | Global and detailed placement | OpenROAD |
| 9 | CTS and routing | OpenROAD |
| 10 | Parasitic extraction and timing closure | OpenRCX |
| 11 | GDSII, DRC and LVS integration | KLayout |
| 12 | AI-driven PPA optimization |  Custom AI contribution |
|  |  |  |

