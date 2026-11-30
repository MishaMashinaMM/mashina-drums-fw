/* SPDX-License-Identifier: GPL-3.0-only */
import {productOf,logicalImage,sha256hex,Package} from './fm1pkg.mjs';
import {Updater} from './fm1ota.mjs';
const $=id=>document.getElementById(id);
const words={
en:["First installation over MASHINA or any incompatible firmware erases stored kits, projects and settings. Compatible DRUMS updates preserve them. Save a backup with the previous firmware's tools first. This is a hardware-test candidate, not a public release.","Connect exactly one FM1 by USB. Close other MIDI apps. Do not disconnect or power off during installation.","I have backed up everything I want to keep and authorize clean initialization if incompatible.","Install MASHINA DRUMS","Verifying package…","Ready","Installation complete. Verify boot and sound on FM1.","Resume only with this same firmware package."],
sr:["Прва инсталација преко MASHINA или другог некомпатибилног фирмвера брише комплете, пројекте и подешавања. Компатибилна DRUMS надоградња их чува. Прво направите резервну копију алатима претходног фирмвера. Ово је верзија за тестирање уређаја.","Повежите само један FM1 преко USB-а. Затворите друге MIDI програме. Не искључујте кабл или напајање током инсталације.","Сачувао/ла сам потребне податке и дозвољавам брисање некомпатибилних података.","Инсталирај MASHINA DRUMS","Провера пакета…","Спремно","Инсталација завршена. Проверите покретање и звук.","Наставите прекинуту инсталацију само истим пакетом."],
es:["La primera instalación sobre MASHINA u otro firmware incompatible borra kits, proyectos y ajustes. Las actualizaciones compatibles de DRUMS los conservan. Guardá una copia con las herramientas del firmware anterior. Versión para pruebas físicas.","Conectá un solo FM1 por USB. Cerrá otras aplicaciones MIDI. No desconectes ni apagues durante la instalación.","Guardé los datos necesarios y autorizo la inicialización si son incompatibles.","Instalar MASHINA DRUMS","Verificando paquete…","Listo","Instalación completa. Comprobá el arranque y el sonido.","Reanudá solo con este mismo paquete."],
ru:["Первая установка поверх MASHINA или другой несовместимой прошивки удаляет наборы, проекты и настройки. Совместимые обновления DRUMS сохраняют данные. Сделайте резервную копию средствами прежней прошивки. Это тестовая версия для устройства.","Подключите только один FM1 по USB. Закройте другие MIDI-приложения. Не отключайте кабель и питание при установке.","Я сохранил нужные данные и разрешаю очистку несовместимых данных.","Установить MASHINA DRUMS","Проверка пакета…","Готово","Установка завершена. Проверьте запуск и звук.","Возобновляйте только с этим же пакетом."],
ja:["旧 MASHINA や非互換ファームウェアからの初回インストールではキット、プロジェクト、設定が消去されます。互換 DRUMS 更新では保持されます。旧ファームウェアのツールで先にバックアップしてください。実機テスト版です。","FM1 を1台だけ USB 接続し、他の MIDI アプリを閉じます。インストール中は切断・電源オフしないでください。","必要なデータをバックアップし、非互換の場合の初期化を許可します。","MASHINA DRUMS をインストール","パッケージ検証中…","準備完了","完了。起動と音を確認してください。","再開は同じパッケージのみ使用してください。"],
hi:["MASHINA या किसी असंगत फ़र्मवेयर पर पहली स्थापना किट, प्रोजेक्ट और सेटिंग मिटाती है। संगत DRUMS अपडेट डेटा रखते हैं। पुराने फ़र्मवेयर के औज़ारों से पहले बैकअप लें। यह हार्डवेयर परीक्षण संस्करण है।","USB से केवल एक FM1 जोड़ें। दूसरे MIDI ऐप बंद करें। स्थापना के दौरान केबल या बिजली न हटाएँ।","ज़रूरी डेटा का बैकअप लिया है और असंगत होने पर साफ़ आरंभ की अनुमति है।","MASHINA DRUMS इंस्टॉल करें","पैकेज की जाँच…","तैयार","स्थापना पूरी। स्टार्टअप और ध्वनि जाँचें।","केवल इसी पैकेज से रुकी स्थापना फिर शुरू करें।"]};
let verified=null,busy=false,lang=new URLSearchParams(location.search).get('lang')||'en';
if(!words[lang])lang='en';
$('lang').value=lang;
const w=()=>words[lang];
function label(){const t=w();document.documentElement.lang=lang==='sr'?'sr-Cyrl':lang;for(const [i,k] of ['warning','instructions','ackText','install'].entries())$(k).textContent=t[i];$('install').disabled=!verified||busy||!$('ack').checked;}
function log(s){$('log').textContent+=s+'\n';}
function status(s){$('status').textContent=s;}
$('lang').onchange=()=>{lang=$('lang').value;label();if(!busy)status(verified?w()[5]:w()[4]);};
$('ack').onchange=label;
label();status(w()[4]);
try{
 const meta=await (await fetch('./firmware/manifest.json',{cache:'no-store'})).json();
 if(meta.product!=='FM-1_918'||meta.file!=='mashina-drums-1.0-device-test.fwsc')throw Error('Unexpected manifest');
 const resp=await fetch('./firmware/'+meta.file,{cache:'no-store'});if(!resp.ok)throw Error('Package download failed');
 const raw=new Uint8Array(await resp.arrayBuffer());
 if(await sha256hex(raw)!==meta.sha256||productOf(raw)!==meta.product)throw Error('Package integrity or identity check failed');
 const pkg=new Package(raw);
 if(pkg.product!==meta.product||pkg.flashSize!==0x93000||pkg.appBase!==0x4000||pkg.appOff!==0x4120||!pkg.entries.some(e=>e.name==='ota.bin'))throw Error('Unexpected firmware package layout');
 verified={image:logicalImage(raw),product:meta.product};
 log('Verified '+meta.file+'\nSHA-256: '+meta.sha256+'\nSource: '+meta.commit);
 status(w()[5]);label();
}catch(e){status(String(e));}
$('install').onclick=async()=>{
 if(!verified||busy||!$('ack').checked)return;
 if(!confirm(w()[0]+'\n\n'+w()[7]))return;
 busy=true;label();$('ack').disabled=true;$('lang').disabled=true;
 try{
  const access=await navigator.requestMIDIAccess({sysex:true});
  const up=new Updater(access,log,{refresh:()=>navigator.requestMIDIAccess({sysex:true})});
  const step=(key,n='')=>{status(key+' '+n);if(key!=='verify'&&key!=='write')log(key+' '+n);};
  const ota=await up.find(id=>id.model==='ota-FM-1');
  if(ota){ota.link.close();if(!(await up.resume(verified.image,step,verified.product)))throw Error('Resume stopped');}
  else await up.install(verified.image,verified.product,step);
  status(w()[6]);log('Verified device identity: '+verified.product);
 }catch(e){status(String(e));log(String(e)+'\n'+w()[7]);}
 finally{busy=false;$('ack').disabled=false;$('lang').disabled=false;label();}
};
