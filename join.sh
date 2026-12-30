# joins the pieces into the folder given as argument
set -e
H="$(cd "$(dirname "$0")"; pwd)"; O="$1/Copy into MX Bikes"; D="$O/plugins/MXRP_Garage_data"
mkdir -p "$O/misc/bg" "$D/Videos" "$D/Logos" "$D/Tapis"
cat "$H"/bg.map.* > "$O/misc/bg/bg.map"
cat "$H"/decor.hd.* > "$D/decor.hd"
cat "$H"/equipe.dat.* > "$D/equipe.dat"
cp "$H/ambiances.dat" "$D/"
cp "$H"/videos/* "$D/Videos/"
cp "$H"/logos/* "$D/Logos/"
cp "$H"/mats/* "$D/Tapis/"
(cd "$O"; sha256sum -c "$H/sums.txt")
