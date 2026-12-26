# TachyonEDA

An open-source, PDK-independent RTL-to-GDSII EDA framework 
written in C++20, with future GPU acceleration and AI-driven 
PPA optimization.

## Development Plan

- [ ] Core flow architecture and design database
- [ ] Verilog parsing and elaboration
- [ ] Logic synthesis and technology mapping
- [ ] Formal equivalence checking
- [ ] Static timing analysis
- [ ] Floorplanning and power planning
- [ ] Placement and clock tree synthesis
- [ ] Global and detailed routing
- [ ] Parasitic extraction and timing closure
- [ ] GDSII generation, DRC and LVS

## Target PDK

- Process: SkyWater SKY130A (130 nm)
- Standard cell library: sky130_fd_sc_hd
- PDK management: Ciel
- Future support: GF180, IHP SG13G2 and ASAP7

## References

- [LibreLane](https://github.com/librelane/librelane) — Flow orchestration
- [Yosys](https://github.com/YosysHQ/yosys) — Logic synthesis
- [ABC](https://github.com/berkeley-abc/abc) — Logic optimization
- [OpenROAD](https://github.com/The-OpenROAD-Project/OpenROAD) — Physical design
- [OpenSTA](https://github.com/The-OpenROAD-Project/OpenSTA) — Timing analysis
- [FastASIC](https://github.com/athralk/FastASIC) — Development reference
- [SkyWater PDK](https://github.com/google/skywater-pdk) — Technology resources
- [Open PDKs](https://github.com/RTimothyEdwards/open_pdks) — PDK preparation

## License

Licensed under the Apache License 2.0.
See [LICENSE](LICENSE) for details.