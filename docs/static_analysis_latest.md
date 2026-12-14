# Static analysis results

Generated on 2026-12-14 16:59 PHT.

Application scope includes each firmware src and include directory plus components/ch9_common/src. The checks enable warning, style, performance and portability diagnostics.

```text
STATIC CODE ANALYSIS - COMPUTER OUTPUT
Tool: Cppcheck | Model: unix32 | Package headers excluded
smart_plug: analysis completed | high=0 medium=0 low=1
  low constVariablePointer components/ch9_common/src/AppNode.cpp:74 - Variable 'name_param' can be declared as pointer to const
multisensor: analysis completed | high=0 medium=0 low=1
  low constVariablePointer components/ch9_common/src/AppNode.cpp:74 - Variable 'name_param' can be declared as pointer to const
Shared-source findings appear in both scans.
```

Package include paths are excluded because Cppcheck cannot parse the installed Xtensa standard library headers. The generic 32-bit model approximates ESP32 data sizes. These checks do not validate physical hardware or establish that flashed firmware matches the checked source.

Reproduce the checks and monitor both boards from the repository root. Use the PlatformIO Python environment with pyserial installed.

```powershell
python tools/analyze_and_monitor.py --ports COM4 COM23 --seconds 30
```

The initial PlatformIO scans completed. A later rerun was blocked by ESP-IDF dependency validation of a missing or broken cJSON license link. The serial demonstration therefore displayed the saved initial results. To display that snapshot again without rerunning analysis, use --results docs/static_analysis_latest.json.

Use --seconds 0 for continuous monitoring and Ctrl+C to stop. Close other monitors holding the same ports first. The script displays the analysis on the computer alongside serial logs. It does not send the analysis to the boards, reset them or flash firmware.
