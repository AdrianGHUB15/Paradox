# Paradox Chess Engine

Paradox is a UCI-compatible chess engine written in C++, its just a fun hobby that i like to work on.

## UCI Options

| Option | Range | Default | Description |
|---|---|---|---|
| **Hash** | 1 to 131072 | 16 | Sets the transposition table size in MiB. A larger hash can store more previously searched positions. |
| **Threads** | 1 to 1 | 1 | Sets the number of CPU threads used for searching, currently a dummy placeholder. |
| **Clear Hash** | Button | N/A | Clears the transposition table, removing previously stored search information. |
| **MultiPV** | 1 to 256 | 1 | Sets the number of principal variations (best lines) displayed during search. A value of 1 displays only the best line.
| **More Info** | yes / no | no | Enables additional search information in the engine's output, providing more detailed search information. This is currently a debug option that i use when needed -> will be removed later |

## Strength

Paradox's rankings:
|----------------------CCRL---------------------|--------COPE---------|
| Version | CCRl Blitz (120 + 1) | CCRL 40 / 15 | **N/A for anything :p** |
|---|---|---|
| Paradox 2.0.0 | ~ 1500 ~ # 800 | N / A | **yet...** |

In no particular order, thanks to these people for contributing either ideas, tests, hardware or help

[Eren Araz](https://github.com/ProgramciDusunur), author of Potential  
[Andrew Grant](https://github.com/AndyGrant), the lead developer of torch and the author of Ethereal  
[Deez](https://github.com/Dejon51), the author of Crustik  
[Dan](https://github.com/kelseyde), an author / contributer of calvin, hobbes and wakwak  
[Gyatso Neesham](https://github.com/GyatsoYT), author of Gyatso  
