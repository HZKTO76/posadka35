// Режиссура реплик: чувство[+чувство] сила | план | жест. Планы: est общий с проходом, ots через плечо, cu крупно, xcu глаза, two вдвоём сбоку, low снизу, mcu по грудь
// жест: talk1…3, point, shake, quarrel, hands_front, hips_hands, wave, cold, smoke, light, look; «>» — взгляд в сторону, «n» — кивок
export const DIR = {
  m1: ['smile .4|est|', 'contempt .5|ots|look', 'grin .35|cu|talk1', 'surprise .6|cu|hands_front', 'smile .5 n|ots|', '', '', '', '', '', 'grin .6|est|hips_hands', 'surprise .45|cu|point', 'resolve .4|ots|talk2', 'resolve .7|cu|'],
  m2: ['grin .5|est|talk1', 'surprise .35|cu|', '', '', '', '', 'smile .5|two|hips_hands', 'resolve .4 n|cu|'],
  m3: ['surprise .5|est|wave', 'surprise .8|cu|look', 'sad .35 >|ots|talk2', 'resolve .3|cu|', 'fear .3|xcu|', 'contempt .8|low|swag', 'contempt .4|cu|', 'anger .45|ots|talk1', 'resolve .7|xcu|', 'contempt .9|low|point', 'anger .5|est|quarrel', 'grin .6 n|cu|'],
  m4: ['resolve .5|est|talk1', 'surprise .4|cu|', 'surprise .5 >|ots|talk2', 'resolve .7|xcu|', '', '', '', 'grin .7|est|talk3', 'resolve .6 n|cu|'],
  m5: ['resolve .5|est|point', 'contempt .3|cu|', 'grin .5|ots|talk1', '', '', '', '', '', 'sad .4 >|est|', 'fear .5|xcu|'],
  m6: ['smile .4|est|wave', 'surprise .35|cu|', 'grin .4|ots|talk2', 'resolve .4|two|point', '', '', '', '', '', '', '', '', '', 'resolve .5|cu|'],
  m7: ['surprise .7|est|talk1', 'sad .4 >|xcu|', '', '', 'smile .3|est|smoke', 'anger .4|cu|', 'resolve .4|ots|talk2', 'surprise .7|xcu|', 'sad .6 >|cu|', 'surprise .5|ots|hands_front', 'smile .35|cu|', 'resolve .6 n|two|point'],
  m8: ['resolve .5|est|point', '', '', '', '', '', '', ''],
  m9: ['anger .8|est|', '', '', '', 'resolve .6|est|', 'sad .8 >|xcu|', 'resolve .5|ots|talk1', 'sad .5+fear .3|cu|'],
  m10: ['fear .5|est|idle_nerv', 'resolve .5|cu|', '', '', '', '', '', ''],
  m11: ['contempt .9|est|hips_hands', 'resolve .8|cu|', '', 'resolve .7 n|xcu|', 'grin .8|low|wave', '', '', '', '', '', '', 'smile .4+sad .3|cu|smoke', 'contempt .6+fear .3|cu|hands_front', 'resolve .9|xcu|', 'sad .5+smile .4 >|cu|', 'anger .7|cu|', 'smile .35 n|ots|', 'sad .5+smile .2|cu|', 'grin .5 n|cu|', 'smile .8|two|hips_hands', 'grin .7|cu|']
};
// кто как слушает и стоит
export const HABIT = { c: ['idle_sure', 'listen'], d: ['hips_hands', 'idle_sure'], r: ['idle_calm', 'listen'], s: ['listen', 'idle_calm'], v: ['idle_calm', 'idle_sure'], n: ['listen', 'idle_nerv'], y: ['hips_hands', 'idle_calm'], b: ['idle_calm', 'smoke'], w: ['swag', 'idle_sure'], g: ['hands_front', 'idle_sure'] };
