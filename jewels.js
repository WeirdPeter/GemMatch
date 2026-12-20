// 六种切工共用同一光源，使用离线 SVG 绘制冠部、腰棱和内部反射。
const jewels=(()=>{
 const regular=(n,r,offset=-90)=>Array.from({length:n},(_,i)=>{
  let a=(offset+i*360/n)*Math.PI/180
  return [50+r*Math.cos(a),50+r*Math.sin(a)]
 })
 const cuts=[
 ['红宝石','460020 930020 df0038 ff2953 ff8191 fff3ed',[[50,3],[73,19],[94,44],[94,56],[73,81],[50,97],[27,81],[6,56],[6,44],[27,19]]],
 ['海蓝宝石','002647 006188 00a9d1 15e2f1 91fffc efffff',regular(16,44)],
 ['黄水晶','782506 c95a00 ff9800 ffd326 fff184 ffffe6',[[43,7],[57,7],[77,41],[96,77],[89,88],[50,89],[11,88],[4,77],[23,41]]],
 ['紫水晶','260747 5c14a4 992be6 cd68ff f7adff fff2ff',[[50,2],[75,13],[87,35],[89,62],[73,85],[50,98],[27,85],[11,62],[13,35],[25,13]]],
 ['祖母绿','003926 007842 00bc64 29ed88 96ffbf f0fff5',[[24,9],[76,9],[89,22],[89,78],[76,91],[24,91],[11,78],[11,22]]],
 ['蓝宝石','06114d 102caa 1554ec 428eff 95caff f4fbff',regular(6,47,0)]
 ]
 function draw([name,palette,points],id){
 const c=palette.split(' ').map(x=>'#'+x),n=points.length
 const center=id===2?[50,57]:[50,50]
 const mix=(a,b,t)=>a.map((x,i)=>+(x*(1-t)+b[i]*t).toFixed(2))
 const ring=t=>points.map(p=>mix(center,p,t))
 const inner=ring(id===4?.64:.57),rim=ring(.945)
 const crown=rim.map((p,i)=>mix(center,mix(p,rim[(i+1)%n],.5),id===4?.91:.87))
 let svg='<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><defs>'
 function gradient(key,colors,x,y){
 svg+='<linearGradient id="'+key+'" x1="'+(1-x)+'" y1="'+(1-y)+'" x2="'+x+'" y2="'+y+'">'
 colors.forEach((v,i)=>svg+='<stop offset="'+i/(colors.length-1)+'" stop-color="'+c[v]+'"/>')
 svg+='</linearGradient>'
 }
 gradient('table',[5,4,3,2,1,3,4],.85,1)
 gradient('rim',[5,4,1,2,5,2],.72,1)
 gradient('light',[5,3,1],1,.7)
 gradient('dark',[0,1,3],.4,1)
 svg+='</defs>'
 function poly(a,color,alpha=1){
 const fill=typeof color==='number'?c[color]:color.startsWith('#')?color:'url(#'+color+')'
 svg+='<polygon points="'+a.join(' ')+'" fill="'+fill+'" opacity="'+alpha+'" stroke="'+fill+'" stroke-width=".34"/>'
 }
 poly(points,'rim');poly(rim,1)
 for(let i=0;i<n;i++){
 const j=(i+1)%n,a=rim[i],b=rim[j],p=inner[i],q=inner[j],m=crown[i]
 const light=m[0]*.6+m[1]<64
 poly([a,b,m],light?[4,5,3][i%3]:[2,0,3,1][i%4])
 poly([a,m,p],['dark',3,1,4,2,0][i%6])
 poly([m,b,q],light?'light':[1,3,0,4,2][i%5])
 poly([p,q,m],['light',0,'dark',2,4,1,3][i%7])
 poly([p,m,mix(p,q,.48)],i%2?5:0,.32)
 }
 poly(inner,'table')
 for(let i=0;i<n;i++){
 const j=(i+1)%n
 poly([inner[i],inner[j],[56,58]],i%3?0:5,i%3?.14:.22)
 }
 poly(inner,'table',.32)
 svg+='<polygon points="'+inner.join(' ')+'" stroke="white" stroke-opacity=".45" stroke-width=".85" fill="none"/>'
 const left=inner.reduce((a,b)=>a[0]+a[1]<b[0]+b[1]?a:b)
 const [x,y]=left
 svg+='<path fill="white" opacity=".94" transform="translate('+x+' '+y+')" d="M0 -10 Q.7 -1 8 0 Q1 1 0 10 Q-1 1 -8 0 Q-1 -1 0 -10"/>'
 svg+='<circle cx="'+(x+7)+'" cy="'+(y-5)+'" r="1.6" fill="white"/></svg>'
 return {name,url:'url("data:image/svg+xml,'+encodeURIComponent(svg)+'")'}
 }
 return cuts.map(draw)
})()
