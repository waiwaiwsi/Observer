# M0v1 观察器修复与复验 · 2026-12-31

基线 [3936a8f](https://github.com/waiwaiwsi/Observer/tree/3936a8f0e91ac7b1ab28e0827497e49fa9f92a5a)。已阅读 [GPT 审查](../chatgpt/m0-acceptance-review.md)和 [dot 独立验收](https://github.com/waiwaiwsi/Observer/blob/d37767260e07c4a205e74289d13470332cdcdbab/docs/dot/m0-acceptance-report.md)。两方均为有条件通过。本次仅修 M0，反应规则、物理日志和种子不变。等待复审。

## 身份丢失

先加回归测试，原实现的 m0.history 确认失败，报 empty source ID lost on restore。A={99}、B={20}，将 99 转到 B 后，A 没有成员行，首次保存就丢掉 A 的身份，单纯比较重新序列化的字节无法检出。

history1 增补 O 行保存空对象 ID。非空对象继续用 M 行。恢复时先检查对象是否存在，测试再比较快照前后的整个成员映射。覆盖灭绝标记、转移轨迹、重载后晚标再重载、从未持有材料的空对象和不存在的 ID。旧格式样本可读并原样写回。旧档已漏掉的键无法可靠补回，旧程序不能读取含 O 行的新档。

## 实际容器平衡

按 dot 的方法，对 18 个二单元状态按 2^(−U) 归一化，按跳变前的驻留时间累计经验分布。种子 99417，两段各预热 2,000 事件、统计 200,000 事件，中间开驱动 20,000 事件。两段总变差距离与 dot 报告一致。0.02 是固定种子回归容差，不是统计置信限。结果仅覆盖该人工小体系。

## Windows x64 · Clang 23.1.8 · Release

按[原复验命令](m0-results.md)将构建目录换为 build-m0-fix，先复验 history 与 balance，再跑全套。

```text
Start 2: m0.balance
1/2 Test #2: m0.balance .......................   Passed    0.35 sec
    Start 6: m0.history
2/2 Test #6: m0.history .......................   Passed    0.01 sec

100% tests passed out of 2

Total Test time (real) =   0.37 sec
Full regression
    Start 1: m0.graph
1/7 Test #1: m0.graph .........................   Passed    0.05 sec
    Start 2: m0.balance
2/7 Test #2: m0.balance .......................   Passed    0.33 sec
    Start 3: m0.drive
3/7 Test #3: m0.drive .........................   Passed    0.10 sec
    Start 4: m0.replay
4/7 Test #4: m0.replay ........................   Passed    0.20 sec
    Start 5: m0.detector
5/7 Test #5: m0.detector ......................   Passed    0.01 sec
    Start 6: m0.history
6/7 Test #6: m0.history .......................   Passed    0.02 sec
    Start 7: m0.references
7/7 Test #7: m0.references ....................   Passed    0.01 sec

100% tests passed out of 7

Total Test time (real) =   0.74 sec
[balance] seed=20261231
vessel seed=99417 recovery=0 duration=39820.7 TV=0.00323927
vessel seed=99417 recovery=1 duration=39767.1 TV=0.00599071
wait=0.248633 fast=0.749285
2 state=0 occupancy=0.333763 forward=100000 reverse=100000 net=0
2 state=1 occupancy=0.666237 forward=100000 reverse=100000 net=0
3 state=0 occupancy=0.142182 forward=33381 reverse=33445 net=-0.00109337
3 state=1 occupancy=0.285659 forward=33213 reverse=33278 net=-0.00111046
3 state=2 occupancy=0.572159 forward=33309 reverse=33374 net=-0.00111046
[detector] seed=20261231
fork=1 negatives=7 false_edges=0
[drive] seed=20261231
on=0 pumps=0 U=-9 Q=-9 W=0
on=1 pumps=1262 U=-12 Q=-2536 W=2524
on=0 pumps=0 U=-12 Q=-2536 W=2524
[graph] seed=20261231
n=2 reachable=18 directed=66
n=3 reachable=208 directed=1200
n=4 reachable=3770 directed=31448
[history] seed=20261231
empty IDs preserved; absent ID distinct; late mark OK
p:A->B ancestry:A->C->D extinct=C,D
[references] seed=20261231
acetic acid dG(cal/mol)=-4487.71 K=1947.66 pD(Pa)=1.9222
DA relative rates 0,5,10,20 mM: 1 5.17193 6.9 9.34386 
[replay] seed=20261231
saved=10000 bytes=334269 continued=10000 tamper=#42
```
