# 🚀 Running HFT Order Matching Engine in VS Code

## Quick Start (3 Ways to Run)

### Method 1: Keyboard Shortcuts ⌨️
- **Ctrl+F5**: Build and run the HFT demo instantly
- **F5**: Run with debugger
- **Ctrl+Shift+B**: Build only

### Method 2: Command Palette 🎯
1. Press `Ctrl+Shift+P`
2. Type "Tasks: Run Task"
3. Select "Build and Run HFT Demo"

### Method 3: Terminal Menu 📋
1. Press `Ctrl+Shift+P`
2. Type "Tasks: Run Task"
3. Choose from:
   - **Build Simple HFT Demo** - Compile the engine
   - **Run Simple HFT Demo** - Execute the program
   - **Build and Run HFT Demo** - Do both automatically

## Project Files Structure 📁

```
HFT-OrderMatchingEngine/
├── simple_main.cpp          ← Main demo (works with MinGW)
├── hft_demo.exe             ← Compiled executable
├── include/                 ← Advanced headers (C++20)
├── src/                     ← Advanced source files
├── .vscode/
│   ├── tasks.json          ← Build & run tasks
│   ├── launch.json         ← Debug configuration
│   ├── settings.json       ← Project settings
│   └── keybindings.json    ← Keyboard shortcuts
└── README.md               ← Full documentation
```

## Expected Output 📊

When you run the demo, you'll see:
```
🚀 HFT Order Matching Engine Demo (Simple Version)
=================================================

Generating initial market depth...
Executed trade #100 - AAPL $116.30 x 264
...

=== Order Book: AAPL ===
Asks (Sell Orders):
  $149.94 x 192
  ...

=== Final Statistics ===
Total Orders: 11000
Total Trades: 8611
Orders/sec: 211,932
Trades/sec: 182,494
```

## Debugging 🐛

1. Set breakpoints in `simple_main.cpp`
2. Press **F5** to start debugging
3. Use VS Code's debug panel to step through code

## Customization ⚙️

Edit `simple_main.cpp` to modify:
- Number of orders: Change `NUM_ORDERS` constant
- Price ranges: Modify `price_dist_` parameters
- Order quantities: Adjust `qty_dist_` ranges
- Symbols: Add more trading symbols

## Performance Tips 🏎️

- **Release Build**: Always use `-O2` optimization
- **Compiler**: MinGW 4.8.1 (C++11) currently configured
- **Upgrade**: Install newer GCC for C++17/C++20 features

## Troubleshooting 🔧

**Build fails?**
- Check MinGW is installed: `g++ --version`
- Verify path in VS Code settings

**Can't run tasks?**
- Reload VS Code: `Ctrl+Shift+P` → "Reload Window"
- Check `.vscode/tasks.json` configuration

**IntelliSense errors?**
- C++ extension installed?
- Check `.vscode/c_cpp_properties.json` paths

## Next Steps 🎯

1. **Experiment**: Modify parameters and rerun
2. **Extend**: Add new order types or matching logic  
3. **Upgrade**: Install newer compiler for full feature set
4. **Profile**: Measure performance improvements

---
**Ready to impress HFT interviewers!** 💼✨
