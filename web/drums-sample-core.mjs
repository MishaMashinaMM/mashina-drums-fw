// SPDX-License-Identifier: GPL-3.0-only
// DRUM-SMP staging model, not the inherited Jiant sample-bank codec.
// Budget is supplied by the device's negotiated payload capacity.
export const SAMPLE_SLOTS = 16;
export const SAMPLE_RATES = Object.freeze([8000, 11025, 16000, 22050, 32000]);
export const emptySamples = () => Array(SAMPLE_SLOTS).fill(null);
function validSlot(sample) {
  if (sample === null) return;
  if (!sample || typeof sample.name !== 'string' ||
      !/^[ -~]{1,16}$/.test(sample.name) || !sample.name.trim() ||
      !SAMPLE_RATES.includes(sample.rate) ||
      !(sample.pcm instanceof Int8Array) || sample.pcm.byteLength === 0)
    throw new Error('Invalid DRUM-SMP sample');
}
export function sampleBudget(slots, capacity) {
  if (!Array.isArray(slots) || slots.length !== SAMPLE_SLOTS ||
      !Number.isSafeInteger(capacity) || capacity <= 0)
    throw new Error('Invalid sample bank or device capacity');
  let used = 0, count = 0;
  const entries = Array.from(slots, (sample, i) => {
    validSlot(sample);
    const bytes = sample === null ? 0 : sample.pcm.byteLength;
    used += bytes;
    if (bytes) count++;
    return {slot: i + 1, name: sample?.name ?? '', rate: sample?.rate ?? 0,
      bytes, seconds: bytes ? bytes / sample.rate : 0};
  });
  return {capacity, used, count, remaining: Math.max(0, capacity-used),
    over: Math.max(0, used-capacity), fits: used <= capacity, entries};
}
// Replacing/clearing a slot never renumbers other slots (kit references).
export function stageSample(slots, index, sample) {
  if (!Array.isArray(slots) || slots.length !== SAMPLE_SLOTS ||
      !Number.isInteger(index) || index < 0 || index >= SAMPLE_SLOTS)
    throw new Error('Invalid sample slot');
  validSlot(sample);
  const next = slots.slice();
  next[index] = sample === null ? null : {
    name: sample.name, rate: sample.rate, pcm: sample.pcm.slice()
  };
  return next;
}
// Call before starting a write. Over-budget banks are never truncated.
export function prepareSamplePayload(slots, capacity) {
  const budget = sampleBudget(slots, capacity);
  if (!budget.fits) throw new Error('Sample bank exceeds device capacity by '+budget.over+' bytes');
  const pcm = new Uint8Array(budget.used);
  let offset = 0;
  const descriptors = Array.from(slots, sample => {
    if (sample === null) return {offset:0,length:0,rate:0,name:''};
    const length = sample.pcm.byteLength;
    const desc = {offset,length,rate:sample.rate,name:sample.name};
    pcm.set(new Uint8Array(sample.pcm.buffer,sample.pcm.byteOffset,length),offset);
    offset += length;
    return desc;
  });
  return {pcm, descriptors, budget};
}
