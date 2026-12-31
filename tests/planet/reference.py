"""Offline W2 reference generation. No simulation runtime imports this file."""
import importlib.metadata as md
import CoolProp.CoolProp as cp
import cantera as ct
from iapws._iapws import _Ice, _Melting_Pressure
from scipy.optimize import brentq
for package in ["CoolProp","cantera","iapws","scipy","numpy"]:
    m = md.metadata(package)
    print(package,m["Version"],str(m.get("License-Expression") or m.get("License"))[:60])
P = 100000
tm = brentq(lambda t:_Melting_Pressure(t)-.1,272,273.16)
ice = _Ice(tm,.1)
print("ice",tm, ice["cp"]*18.015, (cp.PropsSI("H","T",tm+.00001,"P",P,"Water")-1000*ice["h"])*.018015)
for fluid,anchor in [("Water",293.15),("Methane",100)]:
    def prop(key,q):
        return cp.PropsSI(key,"P",P,"Q",q,fluid)
    print(fluid,prop("T",0),prop("Hmolar",1)-prop("Hmolar",0),prop("Cpmolar",1),
          cp.PropsSI("Cpmolar","P",P,"T",anchor,fluid),cp.PropsSI("D","P",P,"T",anchor,fluid))
species = {s.name:s for s in ct.Species.list_from_file("air.yaml")}
g = ct.Solution(thermo="ideal-gas", species=[species["O"],species["O2"]])
for t in range(2800,3501,100):
    g.TP=t,ct.one_atm
    print(t,*(g.standard_enthalpies_RT*ct.gas_constant*t/1000),2*g.standard_gibbs_RT[0]-g.standard_gibbs_RT[1])
for t in [3100,3200]:
    g.TPX=t,ct.one_atm,"O:0.1,O2:0.9"
    g.equilibrate("HP")
    print("HP",t,g.T,g.X[0])
