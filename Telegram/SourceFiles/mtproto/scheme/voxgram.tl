---types---
vl.capabilities#a4f01e70 version:int base_layer:int features:Vector<string> = vl.Capabilities;
vl.walletBalance#0f3614e5 state:string address:string nano:string = vl.WalletBalance;

---functions---
vl.negotiate#9b791555 min_version:int max_version:int = vl.Capabilities;
vl.getWalletBalance#d4965e87 = vl.WalletBalance;
