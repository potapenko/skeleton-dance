"""Make the silent source / first treatment / C++ screening in camera register."""
import argparse
import csv
from pathlib import Path
import subprocess as sp


def check_exposures(negative,destination,owned):
    """A 450-frame strip can still show the next shot on the last tick."""
    import numpy as np
    def grey(path,chain):
        raw=sp.check_output(['ffmpeg','-v','error','-xerror','-nostdin','-threads','1',
            '-filter_threads','1','-filter_complex_threads','1','-i',path,'-an',
            '-vf',chain+'scale=244:180:flags=area,format=gray','-fps_mode','passthrough',
            '-threads:v','1','-f','rawvideo','-'],timeout=40)
        return np.frombuffer(raw,np.uint8).reshape(-1,180,244)
    original=grey(negative,'')
    strip=grey(destination,'crop=976:720:0:0,')
    first=int(owned[0]['film_start'])
    for row in owned:
        anchor=original[int(row['clip_drawing'])].astype(np.int16)
        for n in range(int(row['film_start']),int(row['film_stop'])):
            if np.mean(np.abs(strip[n-first]-anchor))>10:
                raise ValueError(f'Shifted comparison at {n}')


def compare(packet,first,picture,destination):
    with (packet/'timeline.csv').open() as f:
        rows=list(csv.DictReader(f))
    # FFV1 has millisecond ticks local to the handle. Restore its small
    # phase against the nearest preceding global 60 Hz tick BEFORE
    # resampling. Resetting time at 6517 changes several exposure lengths.
    handle=int(rows[0]['source_ms'])
    origin=handle*60//1000
    phase=handle*60-origin*1000
    owned=[r for r in rows if r['ownership']=='owned']
    a,b=int(owned[0]['film_start']),int(owned[-1]['film_stop'])
    if (a,b)!=(16309,16759):raise ValueError('Wrong interval')
    for row in rows:
        camera=(int(row['clip_ms'])*60+phase+500)//1000+origin
        if camera!=int(row['film_start']):raise ValueError('Shifted drawing')
    # The first handle tick rounds to one for this edition. Pad tick
    # zero explicitly so trim counts from the same origin as the sheet.
    filters=(f'[0:v]settb=1/60000,setpts=PTS+{phase},fps=fps=60:start_time=0:round=near,'
             f'trim=start_frame={a-origin}:end_frame={b-origin},setpts=PTS-STARTPTS,'
             'scale=976:720:flags=lanczos:out_range=tv,format=yuv420p,setsar=1[negative];'
             '[1:v]setsar=1[earlier];'
             '[2:v]scale=976:720:flags=area,setsar=1[new];'
             '[negative][earlier][new]hstack=inputs=3:shortest=1[strip]')
    args=['ffmpeg','-v','error','-xerror','-nostdin','-n','-filter_threads','1',
          '-filter_complex_threads','1']
    for path in [packet/'original.mkv',first,picture]:
        args.extend(['-threads','1','-i',path])
    args.extend(['-filter_complex',filters,'-map','[strip]','-an','-threads:v','1',
                 '-c:v','libx264','-preset','veryfast','-tune','animation,zerolatency',
                 '-x264-params','bframes=0:ref=1:rc-lookahead=0:mbtree=0',
                 '-crf','12','-colorspace','bt709','-color_trc','bt709',
                 '-color_primaries','bt709','-color_range','tv','-video_track_timescale','60000',
                 '-map_metadata','-1',destination])
    sp.run(args,check=True,timeout=100)
    ticks=sp.check_output(['ffprobe','-v','error','-threads','1','-select_streams','v',
           '-show_entries','frame=best_effort_timestamp','-of','csv=p=0',destination],
           timeout=35,text=True)
    if [int(s.split(',')[0]) for s in ticks.splitlines() if s.strip()]!=list(range(0,450000,1000)):
        raise ValueError('Short or shifted comparison')
    check_exposures(packet/'original.mkv',destination,owned)


if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    for field in ['packet','baseline','picture','out']:
        ap.add_argument('--'+field,required=True,type=Path)
    opt=ap.parse_args()
    compare(opt.packet,opt.baseline,opt.picture,opt.out)
