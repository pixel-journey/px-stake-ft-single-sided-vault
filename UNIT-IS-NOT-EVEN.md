# A floor of 1 is not an even split

`exchangeRateFloor` of `3` assets and `2` shares is `1`. `isUnitRate` is therefore true. The shares are not worth the same asset.

| Burn | Assets out | Left |
| --- | --- | --- |
| first share | `2` | `1` asset, `1` share |
| second share | `1` | empty |

`2 + 1` is `3`. The ceiling paid the first share the extra asset. A unit floor hid that.

This file does not move a token.
