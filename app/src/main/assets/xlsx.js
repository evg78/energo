/* Минимальный генератор .xlsx (ZIP без сжатия). sheets: [{name, cols:[ширина], rows:[[...]], head:n}] → base64 */
(function(root){
'use strict';
const CRC=(()=>{const t=[];for(let n=0;n<256;n++){let c=n;for(let k=0;k<8;k++)c=c&1?0xEDB88320^(c>>>1):c>>>1;t[n]=c>>>0}return t})();
const crc=b=>{let c=~0;for(let i=0;i<b.length;i++)c=CRC[(c^b[i])&255]^(c>>>8);return~c>>>0};
const x=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])).replace(/[\x00-\x08\x0b\x0c\x0e-\x1f]/g,'');
const col=n=>{let s='';for(n++;n;n=Math.floor((n-1)/26))s=String.fromCharCode(65+(n-1)%26)+s;return s};
function zip(files){
  const enc=new TextEncoder(),out=[],cd=[];let off=0;
  const u=(v,n)=>{const a=[];for(let i=0;i<n;i++)a.push(Math.floor(v/Math.pow(256,i))&255);return a};
  for(const[name,txt]of files){const nm=enc.encode(name),d=enc.encode(txt),h=[...u(20,2),...u(0x800,2),...u(0,2),...u(0,2),...u(0x5C21,2),...u(crc(d),4),...u(d.length,4),...u(d.length,4),...u(nm.length,2),...u(0,2)];
    out.push(Uint8Array.from([0x50,0x4B,3,4,...h]),nm,d);
    cd.push(Uint8Array.from([0x50,0x4B,1,2,...u(20,2),...h,...u(0,2),...u(0,2),...u(0,2),...u(0,4),...u(off,4)]),nm);
    off+=30+nm.length+d.length}
  const cl=cd.reduce((a,b)=>a+b.length,0);
  const all=[...out,...cd,Uint8Array.from([0x50,0x4B,5,6,0,0,0,0,...u(files.length,2),...u(files.length,2),...u(cl,4),...u(off,4),0,0])];
  const r=new Uint8Array(all.reduce((a,b)=>a+b.length,0));let p=0;for(const b of all){r.set(b,p);p+=b.length}return r;
}
function makeXlsx(sheets){
  const H='<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n',M='http://schemas.openxmlformats.org/',W=M+'spreadsheetml/2006/main',O=M+'officeDocument/2006/relationships';
  const f=[['[Content_Types].xml',H+`<Types xmlns="${M}package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/><Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/>${sheets.map((s,i)=>`<Override PartName="/xl/worksheets/sheet${i+1}.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>`).join('')}</Types>`],
  ['_rels/.rels',H+`<Relationships xmlns="${M}package/2006/relationships"><Relationship Id="rId1" Type="${O}/officeDocument" Target="xl/workbook.xml"/></Relationships>`],
  ['xl/workbook.xml',H+`<workbook xmlns="${W}" xmlns:r="${O}"><sheets>${sheets.map((s,i)=>`<sheet name="${x(s.name)}" sheetId="${i+1}" r:id="rId${i+1}"/>`).join('')}</sheets></workbook>`],
  ['xl/_rels/workbook.xml.rels',H+`<Relationships xmlns="${M}package/2006/relationships">${sheets.map((s,i)=>`<Relationship Id="rId${i+1}" Type="${O}/worksheet" Target="worksheets/sheet${i+1}.xml"/>`).join('')}<Relationship Id="rId99" Type="${O}/styles" Target="styles.xml"/></Relationships>`],
  ['xl/styles.xml',H+`<styleSheet xmlns="${W}"><fonts count="2"><font><sz val="11"/><name val="Calibri"/></font><font><b/><color rgb="FFFFFFFF"/><sz val="11"/><name val="Calibri"/></font></fonts><fills count="3"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill><fill><patternFill patternType="solid"><fgColor rgb="FF1F3A5F"/></patternFill></fill></fills><borders count="2"><border/><border><left style="thin"/><right style="thin"/><top style="thin"/><bottom style="thin"/></border></borders><cellStyleXfs count="1"><xf/></cellStyleXfs><cellXfs count="3"><xf xfId="0"/><xf xfId="0" fontId="1" fillId="2" borderId="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center" wrapText="1"/></xf><xf xfId="0" borderId="1" applyBorder="1" applyAlignment="1"><alignment vertical="top" wrapText="1"/></xf></cellXfs><cellStyles count="1"><cellStyle name="Normal" xfId="0" builtinId="0"/></cellStyles></styleSheet>`]];
  sheets.forEach((s,i)=>{
    const rows=s.rows.map((r,ri)=>`<row r="${ri+1}">`+r.map((v,ci)=>{const a=`r="${col(ci)}${ri+1}" s="${ri===0?1:2}"`;
      return v==null||v===''?`<c ${a}/>`:typeof v==='number'&&Number.isFinite(v)?`<c ${a}><v>${v}</v></c>`:`<c ${a} t="inlineStr"><is><t xml:space="preserve">${x(v)}</t></is></c>`}).join('')+'</row>').join('');
    f.push([`xl/worksheets/sheet${i+1}.xml`,H+`<worksheet xmlns="${W}"><sheetViews><sheetView workbookViewId="0"><pane ySplit="1" topLeftCell="A2" activePane="bottomLeft" state="frozen"/></sheetView></sheetViews><cols>${s.cols.map((w,c)=>`<col min="${c+1}" max="${c+1}" width="${w}" customWidth="1"/>`).join('')}</cols><sheetData>${rows}</sheetData><autoFilter ref="A1:${col(s.rows[0].length-1)}${s.rows.length}"/></worksheet>`]);
  });
  const b=zip(f);let bin='';for(let i=0;i<b.length;i+=8192)bin+=String.fromCharCode.apply(null,b.subarray(i,i+8192));
  return btoa(bin);
}
if(typeof module!=='undefined')module.exports={makeXlsx};else root.makeXlsx=makeXlsx;
})(typeof window!=='undefined'?window:globalThis);
