mkdir -p out; P=uz.evg.energo; adb logcat -c
adb install app/build/outputs/apk/debug/app-debug.apk
adb shell am start -W -n $P/.MainActivity; sleep 12
adb forward tcp:9222 localabstract:webview_devtools_remote_$(adb shell pidof $P)
node emu/drive.js > out/log.txt 2>&1; echo "exit $?" >> out/log.txt
adb shell run-as $P ls -la cache/share files/photos >> out/log.txt 2>&1
for f in $(adb shell run-as $P ls cache/share | tr -d '\r'); do adb exec-out run-as $P cat cache/share/$f > out/$f; done
if [ -f emu/signed.apk ]; then   # проверка готового подписанного APK: подпись, установка, обновление поверх
  BT=$(ls -d $ANDROID_HOME/build-tools/* | tail -1); $BT/apksigner verify --verbose --print-certs emu/signed.apk >> out/log.txt 2>&1
  adb uninstall $P; adb install emu/signed.apk >> out/log.txt 2>&1; adb install -r emu/signed.apk >> out/log.txt 2>&1
  adb shell am start -W -n $P/.MainActivity; sleep 10; adb exec-out screencap -p > out/9-signed.png
fi
adb logcat -d | grep -E "AndroidRuntime|chromium.*(Error|error)|$P" | tail -60 > out/logcat.txt; true
