# Architectural Recommendations

| Decision                     | Recommendation                                                                  |
| :---                         | :---                                                                            |
| Replacement-policy ownership | Shared policy is acceptable for your current stateless LRU/FIFO implementations |
| Cache storage                | Keep std::vector for cache sets and cache lines                                 |
| Simulation coordination      | SimulationManager coordinates; CacheResolutionController resolves accesses      |

