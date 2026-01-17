# Seznam vystupnich strategii

# 'X': exitstrategy.Y
# X - poradove cislo strategie
# Y - nazev funkce provadejici vyhodnoceni vystupu umistene v souboru funkce\exitstrategies.py

import functions.exitstrategies as exitstrategy

exit_strategies =  {
                1: exitstrategy.MA5,
                2: exitstrategy.MA10,
                3: exitstrategy.FastShort,
                4: exitstrategy.MopullLimit,
                5: exitstrategy.Market,
                6: exitstrategy.ClosePos,
                7: exitstrategy.MopullLimit_PASL,
                8: exitstrategy.HitPTSL
                }
