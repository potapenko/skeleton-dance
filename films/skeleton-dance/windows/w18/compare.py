"""Synchronized silent desk copy. Source above prior print on the left, revision on the right."""
import argparse
import csv
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


from survey import read_source

CPU = ['ffmpeg', '-nostdin', '-xerror', '-v', 'error', '-n', '-threads', '1',
       '-filter_threads', '1', '-filter_complex_threads', '1']
LENGTH = 650


def compare(packet, baseline, print_path, destination):
    if destination.exists():
        raise FileExistsError('Choose a new desk copy')
    with (packet/'timeline.csv').open() as f:
        rows = [r for r in csv.DictReader(f) if r['ownership']=='owned']
    with TemporaryDirectory(prefix='w18-desk-') as tmp:
        work = Path(tmp)
        with read_source(packet) as source, (work/'reference.y').open('xb') as film:
            for row in rows:
                start, stop = int(row['film_start']), int(row['film_stop'])
                if start != 10846 + film.tell()//(488*360):
                    raise ValueError('Non-contiguous exposure sheet')
                negative = source[int(row['source_drawing'])]
                for _ in range(start, stop):
                    film.write(negative)
            if film.tell() != LENGTH*488*360:
                raise ValueError('Wrong reference length')
        filters = ('[0:v]scale=488:360:in_range=full:out_range=tv,format=yuv420p,setsar=1[s];'
                   '[1:v]scale=488:360:flags=area,setsar=1[b];'
                   '[2:v]scale=976:720:flags=area,setsar=1[r];'
                   '[s][b]vstack=inputs=2:shortest=1[ab];'
                   '[ab][r]hstack=inputs=2:shortest=1[v]')
        cmd = CPU+['-f','rawvideo','-pix_fmt','gray','-s','488x360','-framerate','60',
                   '-i',work/'reference.y']
        for movie in (baseline, print_path):
            cmd.extend(['-threads','1','-protocol_whitelist','file','-i',movie])
        subprocess.run(cmd+['-filter_complex',filters,'-map','[v]','-an','-threads','1',
                            '-c:v','libx264','-preset','veryfast','-tune','animation,zerolatency',
                            '-crf','13','-bf','0','-pix_fmt','yuv420p','-color_range','tv',
                            '-color_trc','bt709','-color_primaries','bt709','-colorspace','bt709',
                            '-video_track_timescale','60000','-fps_mode','passthrough',
                            '-movflags','+faststart',destination], check=True, timeout=210)
        pts = subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0',
                                       '-show_entries','packet=pts','-of','csv=p=0',destination],
                                      timeout=20)
        if list(map(int, pts.splitlines())) != list(range(0, LENGTH*1000, 1000)):
            raise ValueError('Review copy lost a slot')
        subprocess.run(CPU+['-i',destination,'-threads','1','-f','null','-'],check=True,timeout=80)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('packet','baseline','print_path','destination'):
        cli.add_argument(name,type=Path)
    args = cli.parse_args()
    compare(args.packet,args.baseline,args.print_path,args.destination)
