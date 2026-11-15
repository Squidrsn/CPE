// Small Node.js bridge. All flight calculations are in C++.
const http=require('http');
const fs=require('fs');
const path=require('path');
const {execFile}=require('child_process');
const root=__dirname;
const executable=path.join(root,'build','aeroglide');
const names=['normal_glide','low_altitude','severe_headwind','multiple_hazards','tailwind'];
function send(res,status,type,data){res.writeHead(status,{'Content-Type':type,'Cache-Control':'no-store'});res.end(data);}
function csv(text){return text.trim().split(/\r?\n/).slice(1).filter(Boolean).map(line=>line.split(','));}
const server=http.createServer((req,res)=>{
  const url=new URL(req.url,'http://localhost');
  if(req.method==='GET' && (url.pathname==='/'||['/style.css','/script.js'].includes(url.pathname))){
    const name=url.pathname==='/'?'index.html':url.pathname.slice(1);
    const type=name.endsWith('.css')?'text/css':name.endsWith('.js')?'application/javascript':'text/html';
    return fs.readFile(path.join(root,'gui',name),(err,data)=>err?send(res,404,'text/plain','Not found'):send(res,200,type,data));
  }
  if(req.method==='GET' && url.pathname==='/api/scenario'){
    const name=url.searchParams.get('name');
    if(!names.includes(name))return send(res,400,'text/plain','Unknown scenario');
    return send(res,200,'text/plain',fs.readFileSync(path.join(root,'scenarios',name+'.csv'),'utf8'));
  }
  if(req.method==='GET' && url.pathname==='/api/map'){
    return send(res,200,'application/json',JSON.stringify({runways:csv(fs.readFileSync(path.join(root,'data/runways.csv'),'utf8')),obstacles:csv(fs.readFileSync(path.join(root,'data/obstacles.csv'),'utf8')),terrain:csv(fs.readFileSync(path.join(root,'data/terrain.csv'),'utf8'))}));
  }
  if(req.method==='POST' && url.pathname==='/api/run'){
    let body='';req.on('data',chunk=>{body+=chunk;if(body.length>4000)req.destroy();});
    return req.on('end',()=>{
      try{
        const obj=JSON.parse(body);
        const keys=['x','y','altitude','airspeed','glideRatio','landingSpeed','braking','windSpeed','windFrom','clearance'];
        const values=keys.map(k=>Number(obj[k]));
        if(values.some(v=>!Number.isFinite(v)) || values[2]<0 || values[3]<=0 || values[4]<=0 || values[5]<=0 || values[6]<=0 || values[7]<0 || values[9]<0)throw Error('Invalid input values');
        const header='name,x_m,y_m,altitude_m,airspeed_mps,glide_ratio,landing_speed_mps,braking_mps2,wind_speed_mps,wind_from_deg,clearance_m\n';
        const file=path.join(root,'scenarios','web_input.csv');
        fs.writeFileSync(file,header+'web_input,'+values.join(',')+'\n');
        execFile(executable,[root,'scenarios/web_input.csv'],{cwd:root,timeout:10000},(err,stdout,stderr)=>{
          if(err)return send(res,400,'application/json',JSON.stringify({error:stderr||err.message}));
          const results=csv(fs.readFileSync(path.join(root,'results/simulation_results.csv'),'utf8'));
          const trajectory=csv(fs.readFileSync(path.join(root,'results/trajectory.csv'),'utf8'));
          send(res,200,'application/json',JSON.stringify({stdout,results,trajectory}));
        });
      }catch(e){send(res,400,'application/json',JSON.stringify({error:e.message}));}
    });
  }
  send(res,404,'text/plain','Not found');
});
server.listen(8765,'127.0.0.1',()=>console.log('AeroGlide: http://localhost:8765'));
