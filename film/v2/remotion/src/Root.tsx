import React from 'react';
import { Composition } from 'remotion';
import { NobodyHasToDie, NHTD_FRAMES } from './nhtd/Film';

// Nobody Has To Die (film v2). The whole edit lives in src/nhtd/data.ts.
export const RemotionRoot: React.FC = () => (
  <Composition id="NobodyHasToDie" component={NobodyHasToDie} durationInFrames={NHTD_FRAMES} fps={30} width={1920} height={1080} />
);
