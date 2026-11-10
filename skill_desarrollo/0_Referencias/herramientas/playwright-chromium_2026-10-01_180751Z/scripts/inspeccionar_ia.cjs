if (!process.env.IA_AUDIT_OUTPUT_DIR) throw new Error('Indica IA_AUDIT_OUTPUT_DIR para guardar las evidencias en su ejecución.');
const { chromium } = require('/home/vinfrancis/.npm/_npx/e41f203b7505f1fb/node_modules/playwright');
const fs = require('fs');
const path = require('path');
const access = fs.readFileSync('/opt/openproject/skill_desarrollo/0_Referencias/acceso.md', 'utf8').split('## Aplicación: acceso proporcionado por el usuario')[1].split('## ')[0];
const field = label => access.match(new RegExp(label + ':\\s*`?([^`\\n]+)'))[1].trim();
const base = field('URL').replace(/\/$/, '');
(async () => {
 const browser = await chromium.launch({headless:true});
 const page = await browser.newPage({viewport:{width:1680,height:1000}});
 await page.goto(base + '/login');
 await page.locator('#username').fill(field('Usuario'));
 await page.locator('#password').fill(field('Contraseña'));
 await Promise.all([page.waitForURL(url => !url.pathname.endsWith('/login')), page.locator('form').filter({has:page.locator('#password')}).locator('input[type="submit"]').click()]);
 await page.goto(base + '/projects/cmeducativa/ia_colaborativa_menu/configuracion');
 await page.locator('#ia-modelo').waitFor();
 const config = await page.evaluate(() => ({provider: document.querySelector('input[name="proveedor"]:checked')?.value, mode: document.querySelector('input[name="modo"]:checked')?.value, model: document.querySelector('#ia-modelo')?.value}));
 await page.screenshot({path:path.join(process.env.IA_AUDIT_OUTPUT_DIR,'capturas',process.argv[2] + '-' + Date.now() + '-config.png')});
 if (process.argv[2] === 'despues') {
   const probed = page.waitForResponse(r=>r.url().includes('/suscripcion/probar') && r.request().method()==='POST', {timeout:270000});
   await page.locator('#ia-probar').click();
   const response = await probed;
   const data = await response.json();
   console.log(JSON.stringify({subscriptionProbe:{status:response.status(),ok:data.ok,message:data.mensaje}}));
 }
 await page.goto(base + '/projects/cmeducativa/ia_colaborativa_menu');
 const chatFrame = page.frameLocator('iframe.ia-assistant-frame');
 const ui = await chatFrame.locator('body').evaluate(() => ({textareas: [...document.querySelectorAll('textarea')].map(x=>({id:x.id,placeholder:x.placeholder})),buttons:[...document.querySelectorAll('button')].filter(x=>/enviar|nuevo chat/i.test(x.textContent+' '+x.title+' '+x.getAttribute('aria-label'))).map(x=>({id:x.id,label:x.getAttribute('aria-label'),title:x.title,text:x.textContent.trim()}))}));
 await page.screenshot({path:path.join(process.env.IA_AUDIT_OUTPUT_DIR,'capturas',process.argv[2] + '-' + Date.now() + '-chat.png')});
 console.log(JSON.stringify({config,ui}));
 if (process.argv[2] !== 'antes') {
   await chatFrame.locator('button[title="Empezar una conversación"]').click();
   await chatFrame.locator('#ia-chat-input').fill('Hola Sara. Esta es una prueba de conexión: responde únicamente «Conexión verificada». No cambies datos ni crees tareas.');
   const chatted = page.waitForResponse(r=>r.url().endsWith('/ia_colaborativa/chat') && r.request().method()==='POST', {timeout:270000});
   await chatFrame.locator('#ia-chat-send-btn').click();
   const response = await chatted;
   const data = await response.json();
   console.log(JSON.stringify({chat:{status:response.status(),response:data.response,tools:(data.tool_calls||[]).map(t=>t.name),events:(data.events||[]).map(e=>e.type)}}));
   await page.screenshot({path:path.join(process.env.IA_AUDIT_OUTPUT_DIR,'capturas','despues-' + Date.now() + '-respuesta.png')});
   const style = await chatFrame.locator('#ia-chat-input').evaluate(x=>{const s=getComputedStyle(x), r=x.getBoundingClientRect();return {font:s.fontFamily,size:s.fontSize,weight:s.fontWeight,lineHeight:s.lineHeight,color:s.color,background:s.backgroundColor,border:s.border,radius:s.borderRadius,padding:s.padding,width:r.width,height:r.height};});
   console.log(JSON.stringify({style}));
 }
 await browser.close();
})();
