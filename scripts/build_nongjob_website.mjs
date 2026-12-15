#!/usr/bin/env node
// Static-only deployment. Fetch previously published original-data ZIP and
// verification report at BUILD time, never from GitHub in visitors' browsers.
import {mkdir,cp,writeFile,readFile,rm} from "node:fs/promises";
import {createHash} from "node:crypto";
const base="https://github.com/nongjob/Nongjob-reader/releases/download/nongjob-v2-family-preview02/";
const output="website-dist";
async function get(name){const res=await fetch(base+name,{redirect:"follow"});if(!res.ok)throw new Error(name+": HTTP "+res.status);return Buffer.from(await res.arrayBuffer());}
const sha=b=>createHash("sha256").update(b).digest("hex");
function check(list,name,bytes){const row=list.split(/\r?\n/).find(x=>x.trim().split(/\s+/).at(-1)===name);if(!row||row.split(/\s+/)[0]!==sha(bytes))throw new Error("SHA256 mismatch: "+name);}
const zipName="Nongjob-Universal-Starter-Preview02.zip";
const [zip,checks,report,review,docChecks]=await Promise.all([get(zipName),get("SHA256SUMS.txt"),get("RC97-VERIFICATION.json"),get("DISTRIBUTION-REVIEW.md"),get("RC97-DOC-SHA256SUMS.txt")]);
check(checks.toString(),zipName,zip);check(docChecks.toString(),"RC97-VERIFICATION.json",report);check(docChecks.toString(),"DISTRIBUTION-REVIEW.md",review);
if(zip[0]!==0x50||zip[1]!==0x4b)throw new Error("Invalid zip");
const parsed=JSON.parse(report);if(parsed.build!==97||parsed.source!=="e481bbcae2a3a8f7d6ddd40408c7c5bc676d5a24"||parsed.public_binary_clearance!==false)throw new Error("Unexpected report");
await rm(output,{recursive:true,force:true});await cp("website",output,{recursive:true});await mkdir(output+"/downloads",{recursive:true});
for(const [name,bytes] of [[zipName,zip],["RC97-VERIFICATION.json",report],["DISTRIBUTION-REVIEW.md",review]])await writeFile(output+"/downloads/"+name,bytes);
await writeFile(output+"/downloads/SHA256SUMS.txt",sha(zip)+"  "+zipName+"\n");
console.log("Website ready: "+output+" (no public firmware binaries)");
