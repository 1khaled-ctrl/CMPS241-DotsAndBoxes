# Network setup for Sprint 3 (two VMs playing each other)

The two machines only need to reach each other with an IP address. Alpine has
no firewall by default, so nothing to open.

## Option A — both VMs on the same laptop (easiest for the demo)

1. Clone the VM (VMware: **VM → Manage → Clone**, "full clone"), or set up a
   second Alpine VM with `docs/alpine_setup.md`.
2. In **both** VMs: **VM → Settings → Network Adapter → Host-only**
   (or NAT: VMs on the same NAT network also see each other).
3. Boot both. On the host VM press **Alt+F2**, log in as root and run
   `ip addr`: the IP is on the `inet` line of `eth0` (for example
   `192.168.56.101`). Press **Alt+F1** to go back to the game and choose `3`.
4. On the other VM choose `4` and type that IP.

## Option B — two different laptops

1. In each VM: **Network Adapter → Bridged** (the VM gets an IP from the
   real Wi-Fi / router, like a normal computer).
2. Both laptops on the same network. University Wi-Fi often blocks devices
   from talking to each other ("client isolation"): if `join` keeps failing,
   use a **phone hotspot** for both laptops.
3. Same steps 3 and 4 as above.

## If join fails

On the second screen (**Alt+F2**, log in as root):

```sh
ip addr                 # look for "inet" on eth0
ifup eth0               # or: rc-service networking restart
ping 192.168.56.101     # from the guest VM: does it reach the host?
```

`setup-alpine` already configured `eth0` with DHCP (file `/etc/network/interfaces`).

## Update the game on the VM

```sh
cd /root/DotsAndBoxes
git pull
make
```

The `/etc/inittab` autostart from Sprint 1 does not change: the menu now has
the two network options.
