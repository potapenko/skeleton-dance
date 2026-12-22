"""Make the silent, private four-up comparison on the original 60 Hz clock."""
import argparse
import csv
from pathlib import Path
import subprocess


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('packet','baseline','picture','out'):
        p.add_argument('--'+name, type=Path, required=True)
    arg = p.parse_args()
    with (arg.packet/'timeline.csv').open() as f:
        timeline = list(csv.DictReader(f))
    owned = [row for row in timeline if row['ownership']=='owned']
    first,end = int(owned[0]['film_start']),int(owned[-1]['film_stop'])
    assert (first, end) == (18111,18989)
    offset = int(timeline[0]['source_ms'])*60
    for row in timeline:
        # Converting relative milliseconds first and adding a rounded
        # edit origin later can move a short exposure by one slot.
        tick = offset + int(row['clip_ms'])*60
        if (tick+500)//1000 != int(row['film_start']):
            raise ValueError('Reference clock changed')
    cmd = ['ffmpeg','-nostdin','-v','error','-xerror','-n',
           '-filter_threads','1','-filter_complex_threads','1']
    for file in (arg.packet/'original.mkv',arg.baseline,arg.picture):
        cmd += ['-threads','1','-i',str(file)]
    scale = 'scale=976:720:flags=area:out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1'
    layout = (
        f'[0:v]settb=1/60000,setpts=PTS+{offset},fps=fps=60:round=near,'
        f'trim=start_pts={first}:end_pts={end},setpts=PTS-STARTPTS,'
        'scale=976:720:flags=lanczos:out_range=tv,format=yuv420p,setsar=1,split[original][gray];'
        f'[1:v]{scale}[old];[2:v]{scale},split[current][color];'
        '[gray][color]blend=all_expr=(A+B)/2:shortest=1[overlay];'
        '[original][old]hstack=shortest=1[row1];'
        '[overlay][current]hstack=shortest=1[row2];'
        '[row1][row2]vstack=shortest=1[proof]'
    )
    cmd += ['-filter_complex',layout,'-map','[proof]','-map_metadata','-1','-an',
            '-threads:v','1','-c:v','libx264','-preset','veryfast','-crf','15',
            '-x264-params','bframes=0:ref=1:rc-lookahead=0:sync-lookahead=0:mbtree=0:'
                           'colorprim=bt709:transfer=bt709:colormatrix=bt709',
            '-color_range','tv','-color_primaries','bt709','-colorspace','bt709',
            '-color_trc','bt709','-video_track_timescale','60000','-fps_mode','passthrough',
            str(arg.out)]
    subprocess.run(cmd, check=True, timeout=360)
    probe = ['ffprobe','-v','error','-threads','1','-select_streams','v:0','-show_entries',
             'frame=pts','-of','csv=p=0',str(arg.out)]
    text = subprocess.check_output(probe, timeout=70, text=True)
    pts = [int(line.split(',')[0]) for line in text.splitlines() if line.strip()]
    if pts != list(range(0,1000*(end-first),1000)):
        raise ValueError('Short or shifted comparison')
    print(len(pts),'decoded comparison pictures on the film clock')


if __name__ == '__main__':
    main()
