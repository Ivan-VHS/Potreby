import test from "node:test";import assert from "node:assert/strict";import{readFileSync}from"node:fs";
const c=JSON.parse(readFileSync(new URL("../reaper-runtime.adoption.v1.json",import.meta.url),"utf8"));
test("Reaper is mandatory for the five source formats",()=>{assert.equal(c.runtime_authority.mandatory,true);assert.deepEqual(Object.keys(c.format_routes).sort(),[".gdr",".ka",".most",".opl",".ptl"]);});
test("the native deterministic game loop remains authoritative",()=>{assert.equal(c.host_boundary.simulation_determinism_owned_by,"Potreby C++20 core");assert.equal(c.host_boundary.general_runtime_in_fixed_tick_loop,false);});
