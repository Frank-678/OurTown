// Hand-drawn SVG tiles. Game state and controls live in game.js.
const art = (() => {
  const ink='#27394a', paints=['#ff795f','#68baff','#ffbd43','#bb94f2','#75d6ab','#ff98ba'];
  const svg=(view,inside,w=3)=>`<svg aria-hidden="true" viewBox="${view}" fill="none" stroke="${ink}" stroke-width="${w}" stroke-linejoin="round" stroke-linecap="round">${inside}</svg>`;
  const path=(d,c='none')=>`<path d="${d}" fill="${c}"/>`;
  const dot=(x,y,r,c=ink)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${c}"/>`;
  const box=(x,y,w,h,c,r=2)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}" rx="${r}"/>`;
  const at=(x,y,g,z=1)=>`<g transform="translate(${x} ${y}) scale(${z})">${g}</g>`;
  const icons={
    book:'M12 6Q8 3 2 5V19Q8 17 12 20Q16 17 22 19V5Q16 3 12 6V20',
    plus:'M12 4V20M4 12H20',x:'M5 5L19 19M5 19L19 5',arrow:'M9 6L15 12L9 18',
    users:'M2 20V18Q2 14 8 14T14 18V20M8 11A4 4 0 1 0 8 3A4 4 0 1 0 8 11M16 4Q22 8 16 11M17 14Q22 15 22 20',
    undo:'M4 4V11H11M4 11Q8 4 15 6T20 16Q18 21 11 20',
    flag:'M5 21V4Q10 1 14 4T21 4V14Q18 17 14 14T5 14',
    history:'M2 4V10H8M3 10A9 9 0 1 1 4 17M12 7V12L16 14',
    move:'M3 10L21 3L14 21L11 13Z',door:'M3 21H21M6 21V4H18V21M14 13V12',
    bag:'M8 7V5Q12 0 16 5V7M4 13V10Q4 7 8 7H16Q20 7 20 10V13M4 13H20V21H4ZM9 17H15',
    combat:'M4 3H8L20 16L16 20L4 7ZM13 21L21 13M17 17L21 21M4 20L9 15M3 14L10 21M15 8L19 4H21V7L18 11',
    aim:'M12 2V7M12 17V22M2 12H7M17 12H22M12 4A8 8 0 1 0 12 20A8 8 0 1 0 12 4',
    star:'M10 3Q11 11 19 12Q11 13 10 21Q9 13 1 12Q9 11 10 3ZM19 2V8M16 5H22',
    list:'M3 6H4M3 12H4M3 18H4M9 6H21M9 12H21M9 18H21',
    search:'M10 3A7 7 0 1 0 10 17A7 7 0 1 0 10 3M15 15L21 21',
    map:'M2 5L9 2L15 5L22 2V19L15 22L9 19L2 22ZM9 2V19M15 5V22'
  };
  function icon(id){return svg('0 0 24 24',path(icons[id]),2.1)}
  function face(i){
    const c=paints[i%6];
    const hat=[
      path('M8 24Q9 5 26 6Q43 6 44 24Z',c)+box(6,20,41,6,c,3)+path('M27 7Q32 10 32 19')+dot(25,6,2,c),
      dot(26,6,4,'white')+path('M9 23Q10 8 26 8T43 23Z',c)+box(7,19,38,8,c,3)+path('M15 21V25M22 21V25M29 21V25M36 21V25'),
      path('M12 23L8 8L19 15L26 4L33 15L44 8L40 23Z',c)+dot(26,17,2,'white')
    ];
    return svg('0 0 52 52',dot(26,30,18,'#ffe1b4')+hat[i%3]+
      dot(19,32,1.3)+dot(33,32,1.3)+path('M23 38Q26 41 29 38')+
      '<g stroke="none">'+dot(14,37,2.6,'#ff9f89')+dot(38,37,2.6,'#ff9f89')+'</g>',2.6);
  }
  const shade='<ellipse cy="1" rx="59" ry="11" fill="#4d703e" opacity=".22" stroke="none"/>';
  const flag=(x,y,c)=>at(x,y,path('M0 28V0')+path('M1 1L23 7L1 14Z',c));
  const windowAt=(x,y)=>at(x,y,box(-8,-10,16,20,'#89d5ec')+path('M-8 0H8M0 -10V10'));
  function house(i,open=false){
    const c=paints[i%6];
    return box(-46,-65,92,65,'#fff1c6',5)+box(19,-95,16,32,'#b66e4c')+
      box(16,-100,22,9,'#f8c89c')+path('M-55 -58L0 -107L55 -58V-48H-55Z',c)+
      '<path d="M-43 -60L0 -98L27 -75" stroke="#fff" opacity=".54" stroke-width="5"/>'+
      path('M-55 -55H55M-46 -9H46')+dot(0,-74,8,'#ffe197')+
      windowAt(-29,-29)+windowAt(29,-29)+box(-12,-35,24,35,open?'#495164':'#bb704a',4)+
      (open?'':dot(5,-17,2.4,'#ffd771'))+box(-18,-5,36,8,'#e7b16e');
  }
  function site(type,i,open){
    let body;
    if(type==='tower'){
      body=flag(0,-147,'#ff674c')+path('M-37 0L-29 -91H29L37 0Z','#fff4cc')+
        path('M-44 -86L0 -127L44 -86Z','#4994d0')+path('M-28 -96L0 -121L20 -103','#94daec')+
        box(-39,-86,78,11,'#6fb6e2')+windowAt(0,-58)+box(-38,-43,76,9,'#e6a668')+
        box(-12,-27,24,28,'#936449',9)+path('M-27 -15H-19M18 -27H29M-22 -66H-17M14 -51H25');
    }else if(type==='church'){
      body=box(-46,-48,92,48,'#ffedcd')+path('M-55 -40L-37 -71H37L55 -40Z','#ac8de2')+
        box(-18,-83,36,83,'#fff7d7')+path('M0 -133V-111M-8 -124H8')+
        path('M-26 -76L0 -115L26 -76Z','#aa8ce3')+dot(0,-57,9,'#fdc34d')+
        windowAt(-32,-23)+windowAt(32,-23)+box(-10,-31,20,32,'#965739',10);
    }else if(type==='arena'){
      const sword=path('M0 -86L7 -75V-28H-7V-75Z','#f6feff')+box(-4,-28,8,19,'#a96d47')+box(-15,-32,30,7,'#ffbf44');
      body=flag(-49,-79,'#ff7253')+flag(45,-79,'#68baff')+
        '<ellipse cy="-19" rx="64" ry="26" fill="#ba7945"/><ellipse cy="-28" rx="64" ry="26" fill="#ffdf88"/>'+
        path('M-51 -6V-12M-29 3V-4M0 5V-1M29 3V-4M51 -6V-12')+
        `<g transform="translate(0 5) rotate(44 0 -54)">${sword}</g><g transform="translate(0 5) rotate(-44 0 -54)">${sword}</g>`;
    }else body=house(i,open);
    return svg('-72 -151 144 169',shade+body,3.7);
  }
  function island(){
    const coast='M84 177Q75 129 133 104T262 74Q314 23 406 41Q483 20 552 74Q719 59 724 175Q790 235 740 325Q755 417 652 442Q590 483 526 475Q415 538 305 489Q256 472 204 468Q81 450 75 378Q30 342 56 290Q22 210 84 177Z';
    const trail='M168 201Q254 271 400 219Q558 259 633 203M177 207Q134 291 183 374Q259 436 397 418Q510 443 618 380Q690 324 633 208M400 218Q382 337 404 422M182 379Q252 303 398 317Q508 296 623 381M396 318L730 296';
    const tree=box(-4,-14,8,19,'#b78450')+path('M0 -39L-13 -17H-8L-17 -4H17L8 -17H13Z','#479a64')+path('M0 -30L-5 -20M-5 -13L-9 -8');
    const forest=[[90,175],[114,148],[246,110],[278,123],[541,111],[572,130],[704,184],[686,144],[104,275],[104,314],[291,303],[312,281],[507,264],[530,282],[670,416],[704,374],[246,450],[276,458],[500,455],[550,440],[74,233],[140,414]];
    const boat=path('M-31 0H31L20 13H-20Z','#be7346')+path('M0 -3V-51')+path('M-4 -43L-26 -7H-4Z','#fffbea')+path('M5 -40V-7H24Z','#ff8361');
    return svg('0 0 800 550',`<defs>
      <pattern id="sea" width="93" height="61" patternUnits="userSpaceOnUse"><rect width="94" height="62" stroke="none" fill="#82d6e5"/><path d="M16 14h19m6 0h4m16 28h14" stroke="#b6f3f4"/></pattern>
      <pattern id="grass" width="74" height="58" patternUnits="userSpaceOnUse"><rect width="75" height="59" stroke="none" fill="#b0d981"/><path d="M13 16l-2 -4m7 4l2 -5" stroke="#8ac36d"/><circle cx="51" cy="40" r="2" fill="#fff6ab" stroke="none"/></pattern></defs>
      <rect width="800" height="550" stroke="none" fill="url(#sea)"/>
      ${[['#a6ebed',53,0],['#fffbdd',32,9],['#bd915a',26,8],['#ffe3a2',22,0]].map(([c,w,y])=>`<path d="${coast}" transform="translate(0 ${y})" stroke="${c}" stroke-width="${w}" fill="url(#grass)"/>`).join('')}
      <path d="${trail}" stroke-width="30" stroke="#d6bb70"/><path d="${trail}" stroke-width="25" stroke="#f9df99"/>
      <path d="${trail}" stroke-width="3" stroke="#e4bf79" stroke-dasharray="4 22"/>
      ${forest.map(([x,y],i)=>at(x,y,tree,.72+i%4*.13)).join('')}
      ${at(61,487,boat,.83)}${at(744,472,boat,.54)}
      ${at(712,281,[0,1,2,3,4].map(i=>box(i*12,0,13,33,'#d19459')).join('')+dot(6,2,5,'#ab7048')+dot(54,32,5,'#ab7048'))}`,2.6);
  }
  return {icon,face,paints,site,island:island(),logo:svg('-62 -112 124 122',house(0),6)};
})();
