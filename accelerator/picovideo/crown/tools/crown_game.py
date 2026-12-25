"""Crown game coordinator for the native-C graphics viewer.

Rules/tables are recovered from assets/crown/original-game.bas. Game state is
host-side; the C renderer receives a room grid and at most one living enemy.
"""
import json
import math
import random
import textwrap
from collections import deque
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
DATA=json.loads((ROOT/'assets/crown/game-data.json').read_text())
ROSTER=json.loads((ROOT/'assets/crown/monsters/roster.json').read_text())
MONSTER_ART={item['name']:item['id'] for item in ROSTER}
DIRECTIONS=((0,-1),(1,0),(0,1),(-1,0))
ANGLES=(48,0,16,32)
HELP=[('Q / Z / O / P','North / south / west / east'),('Arrow keys','Turn and walk in first person'),
      ('A','Attack with sword'),('F','Fire arrow'),('S','Search for a secret passage'),
      ('G','Grab nearby treasure or equipment'),('D','Drink potion'),('Space','Open an ordinary room door'),('U then K','Use key on a locked stair door'),
      ('U then J','Use jumping ring'),('U then F','Use flame scroll'),('U then T','Use teleport gem'),
      ('I','Inventory'),('W','Wait / pause'),('H','Help'),('Y / N','Answer prompts')]
VALUES=(0,20,50,15,30,300,200,75,125,75,50)
ITEM_NAMES=('Small diamonds','Large diamonds','Small rubies','Large rubies','Gold statues',
            'Silver statues','Bronze statues','Pearls','Gold rings','Sapphires','Bronze key',
            'Silver key','Gold key','Crystal key','The Crown','Sword','Shield','Helmet','Armor',
            'Jumping ring','Flame scroll','Teleport gem','Protection ring','Arrows','Potions')


class CrownGame:
    def __init__(self,seed=None):
        self.rooms={(r['level'],r['id']):r for r in DATA['rooms']}
        self.reset(seed)

    def reset(self,seed=None):
        self.seed=seed if seed is not None else random.SystemRandom().randrange(1,2**31)
        self.rng=random.Random(self.seed);self.frame=0;self.turns=0
        self.inventory=[0]*26
        for i in (16,17,18,19):self.inventory[i]=1
        self.inventory[24]=20;self.inventory[25]=5
        self.hp=20;self.max_hp=20;self.experience=0;self.character_level=1
        self.level=1;self.room=1;self.direction=0;self.angle=48;self.pitch=0
        self.opened=set();self.secrets={};self.passages=set();self.visited=set();self.states={};self._grid_key=None
        self.modal='';self.finished='';self.message='Find the Crown in the third level, then return to the world.'
        self.reveal=None;self.inventory_cursor=0
        self.use_pending=False;self.swap_pending=None;self.attack=None;self.render_attack=None;self.projectile=None;self.sword_sequence=0
        self.enemy_animation=0;self.epoch=getattr(self,'epoch',0)+1
        self.hit_flash=0;self.search_notice=0;self.search_notice_ticks=0;self.notice_serial=0
        self.enemy_due=90
        self.sound_seq=0;self.sound_events=[]
        self._create_dungeon();self.enter(1,1,0)

    def cue(self,name):
        self.sound_seq+=1;self.sound_events.append(dict(id=self.sound_seq,cue=name))
        self.sound_events=self.sound_events[-8:]

    @property
    def record(self):return self.rooms[(self.level,self.room)]
    @property
    def state(self):return self.states[(self.level,self.room)]
    @property
    def enemy(self):return self.state['enemy']

    def _create_dungeon(self):
        for key in self.rooms:
            loot=[0,0]
            if self.rng.random()>.33:loot=[self.rng.randint(1,10),self.rng.randint(1,3)+self.rng.randrange(key[0]+1)]
            self.states[key]={'loot':loot,'enemy':None,'monster':self.rng.randrange(10) if self.rng.random()<.33 else -1}
        self.states[self.rng.choice(list(self.rooms))]['loot']=[23,1]
        for level in range(1,4):
            keys=[(level,r) for r in range(1,41)]
            for item,count,lo,hi in ((24,5,1,7),(25,5,1,3)):
                for _ in range(count):self.states[self.rng.choice(keys)]['loot']=[item,self.rng.randint(lo,hi)]
            # Critical keys and movement items occupy distinct reachable rooms.
            # This avoids the original initializer overwriting a progression item.
            for item in (10+level,10+level,19+level):
                empty=[key for key in keys if not self.states[key]['loot'][0]]
                self.states[self.rng.choice(empty or keys)]['loot']=[item,1]
            if level>1:
                empty=[key for key in keys if not self.states[key]['loot'][0]]
                self.states[self.rng.choice(empty or keys)]['loot']=[21,self.rng.randint(level,level+2)]
            for item in range(16,20):
                empty=[key for key in keys if not self.states[key]['loot'][0]]
                if empty:self.states[self.rng.choice(empty)]['loot']=[item,level+1]
        self.states[(3,40)]['loot']=[15,1]

    def grid(self):
        key=(self.level,self.room,self.level in self.opened,self.secrets.get((self.level,self.room),0))
        if self._grid_key==key:return self._grid_value
        cells=[list(row) for row in self.record['grid']]
        secret=self.record['secret'];mask=self.secrets.get((self.level,self.room),0)
        for side in range(4):
            a,b,c=secret[side*3:side*3+3]
            if not a or not mask&(1<<side):continue
            points=[(x,b) for x in range(a,c+1)] if side%2==0 else [(a,y) for y in range(b,c+1)]
            for x,y in points:
                if 0<=x<32 and 0<=y<22:cells[y][x]='.'
        if self.room==40:
            x,y=((13,11),(11,13),(8,13))[self.level-1]
            cells[y][x]='.' if self.level in self.opened else 'T'
        self._grid_key=key;self._grid_value=cells
        self._nearest_cache={};self._free_points=None
        return cells

    def free(self,x,y):
        nb,eb,sb,wb=self.record['bounds']
        return wb<=x<=eb and nb<=y<=sb and self.grid()[y][x] not in '#T'

    def safe_point(self,x,y):
        if self.free(x,y):return x,y
        self.grid()
        if (x,y) not in self._nearest_cache:
            if self._free_points is None:self._free_points=[(a,b) for b in range(22) for a in range(32) if self.free(a,b)]
            if not self._free_points:raise ValueError('Room has no walkable cells')
            self._nearest_cache[(x,y)]=min(self._free_points,key=lambda p:((p[0]-x)**2+(p[1]-y)**2,p[1],p[0]))
        return self._nearest_cache[(x,y)]

    def enter(self,level,room,direction):
        if (level,room) not in self.rooms:raise ValueError('Unavailable archived level')
        old_level,old_room=self.level,self.room
        self.level,self.room,self.direction=level,room,direction;self.angle=ANGLES[direction]
        back=(direction+2)%4;expected=old_room if old_level==level else old_level*100+old_room
        if self.record['exits'][back]==expected:self.passages.add((level,room,back))
        sx,sy=self.record['starts'][direction*2:direction*2+2]
        x,y=self.safe_point(sx,sy);self.px=x*256+128;self.pz=y*256+128
        self.visited.add((level,room));self.attack=None;self.enemy_animation=0;self.projectile=None
        self.enemy_due=self.frame+90
        if self.enemy is None and self.state['monster']>=0:self.spawn_enemy(self.state['monster'],announce=False)
        if self.enemy and (self.enemy['x'],self.enemy['y'])==(x,y):
            # A surviving room creature may have walked onto an arrival square.
            # Never place it inside the player: melee needs a nonzero direction.
            choices=[(a,b) for b in range(22) for a in range(32) if self.free(a,b) and (a,b)!=(x,y)]
            if choices:
                x,y=min(choices,key=lambda p:((p[0]-x)**2+(p[1]-y)**2,p[1],p[0]))
                self.px=x*256+128;self.pz=y*256+128
        if old_level!=level:self.cue('level')
        self.message=f"{self.record['name']} — level {level}, room {room:02d}."

    def creature(self,kind):return DATA['creatures'][self.level-1][kind]

    def spawn_enemy(self,kind,announce=True):
        starts=list(zip(self.record['starts'][::2],self.record['starts'][1::2]));self.rng.shuffle(starts)
        x,y=max((self.safe_point(*p) for p in starts),key=lambda p:(p[0]*256+128-self.px)**2+(p[1]*256+128-self.pz)**2)
        if (x,y)==(self.px//256,self.pz//256):
            choices=[(a,b) for b in range(22) for a in range(32) if self.free(a,b) and (a,b)!=(x,y)]
            if not choices:return
            x,y=max(choices,key=lambda p:(p[0]*256+128-self.px)**2+(p[1]*256+128-self.pz)**2)
        spec=self.creature(kind)
        self.state['enemy']={'kind':kind,'x':x,'y':y,'hp':sum(self.rng.randint(1,8) for _ in range(spec['dice']))}
        if announce:self.cue('encounter')

    def render_grid(self):
        cells=self.grid()
        mask=sum(1<<d for d in range(4) if (self.level,self.room,d) in self.passages)
        render_key=(*self._grid_key,mask)
        if getattr(self,'_render_grid_key',None)==render_key:return self._render_grid_value
        nb,eb,sb,wb=self.record['bounds'];out=[]
        waterside=any('~' in row for row in cells)
        for y in range(32):
            for x in range(32):
                char=cells[y][x] if y<22 else '#'
                if self.room==40 and self.level<3 and self.level in self.opened and (x,y)==((13,11),(11,13))[self.level-1]:char='V'
                if char=='#' and waterside and any(0<=xx<32 and 0<=yy<22 and cells[yy][xx]=='~'
                        for xx,yy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1))):
                    # Original map strokes beside blue paper are shoreline/dock
                    # edges. Keep rules collision intact, but do not extrude them.
                    char='B'
                if not(wb<=x<=eb and nb<=y<=sb):
                    char='.' if waterside else '#'
                    if y<22 and cells[y][x]=='~':char='~'
                    elif y<22 and cells[y][x]=='#' and waterside:char='B'
                    # Timber exit faces, placed outside the original playable bounds.
                    side=0 if y==nb-1 and wb<=x<=eb and cells[nb][x] not in '#T' else \
                         1 if x==eb+1 and nb<=y<=sb and cells[y][eb] not in '#T' else \
                         2 if y==sb+1 and wb<=x<=eb and cells[sb][x] not in '#T' else \
                         3 if x==wb-1 and nb<=y<=sb and cells[y][wb] not in '#T' else -1
                    if side>=0:
                        target=self.record['exits'][side]
                        char=('V' if target//100>self.level else 'U') if mask&(1<<side) and target>100 else 'E' if mask&(1<<side) else 'T'
                out.append(ord(char))
        self._render_grid_key=render_key;self._render_grid_value=bytes(out)
        return self._render_grid_value

    def enemy_art(self):
        if not self.enemy:return 0
        name=self.creature(self.enemy['kind'])['name'].lower().replace('gt ','giant ')
        return MONSTER_ART[name]

    def enemy_pose(self):
        age=self.enemy_animation
        if age and self.enemy_art()==20:
            return 2 if age>20 else 3 if age>16 else 4 if age>11 else 5 if age>5 else 4
        return 2 if age>18 else 3 if age>10 else 0 if age else (self.frame//18)%2

    def render_state(self):
        enemy=self.enemy;lx,ly=self.safe_point(*self.record['loot'])
        text=("GAME OVER. Y: NEW GAME  N: END" if self.finished=='dead' else
              'YOU HAVE SAVED THE WORLD. PLAY AGAIN? Y/N' if self.finished=='won' else self.message)
        text=text.replace('\u2014','-').replace('\u2019',"'").upper()
        text='\n'.join(textwrap.wrap(text,47,max_lines=2,placeholder='...'))
        message=list(text.encode('ascii','replace')[:96].ljust(96,b'\0'))
        return [self.px,self.pz,int(self.angle),(enemy['x']*256+128 if enemy else 0),
                (enemy['y']*256+128 if enemy else 0),self.enemy_art(),int(enemy is not None),
                lx*256+128,ly*256+128,self.state['loot'][0],self.hp,self.max_hp,self.level,self.room,
                (3 if any(word in self.record['name'].lower() for word in ('bridge','dock')) else self.record['theme']),self.level*100+self.room,self.epoch,
                (self.attack['age']|(self.attack.get('style',0)<<8)|(1024 if self.attack.get('contact') else 0)) if self.attack else 0,(int(self.attack['bow']) if self.attack else 0)|(self.glove_tier()<<8),
                self.enemy_pose(),
                int(self.projectile is not None),int(self.projectile['x']) if self.projectile else 0,
                int(self.projectile['y']) if self.projectile else 0,
                int(self.projectile['dx']*256) if self.projectile else 0,int(self.projectile['dy']*256) if self.projectile else 0,
                self.hit_flash,self.search_notice if self.search_notice_ticks else 0]+message+[self.pitch,int(self.angle*256)%16384,
                    self.reveal['item'] if self.reveal else 0,self.reveal['age'] if self.reveal else 0]

    def glove_tier(self):
        return 0 if self.inventory[19]<=1 else 1 if self.inventory[19]<4 else 2

    def move(self,dx,dy,discrete=False):
        nx=self.px+dx;nz=self.pz+dy;x=nx//256;y=nz//256
        nb,eb,sb,wb=self.record['bounds']
        side=0 if y<nb else 1 if x>eb else 2 if y>sb else 3 if x<wb else -1
        if side>=0:
            if (self.level,self.room,side) not in self.passages:
                self.message='Door closed. Face it and press Space to open it.';return False
            self.direction=side;target=self.record['exits'][side]
            if not target:self.town();return True
            level=self.level
            if target>100:level,target=divmod(target,100)
            self.enter(level,target,side);return True
        # Small radius prevents clipping through thin walls during free walking.
        radius=32
        def corner_free(cx,cy):return not(wb<=cx<=eb and nb<=cy<=sb) or self.free(cx,cy)
        if all(corner_free((nx+ox)//256,(nz+oz)//256) for ox in (-radius,radius) for oz in (-radius,radius)):
            if self.enemy and (x,y)==(self.enemy['x'],self.enemy['y']):return False
            self.px,self.pz=nx,nz
            if discrete:self.enemy_response()
            return True
        self.message='The way is blocked.';return False

    def progress(self):
        self.character_level=1+sum(self.experience>n for n in (2000,4000,8000,17000,35000,70000))
        self.max_hp=10+self.character_level*10

    def donate(self):
        self.experience+=sum(self.inventory[i]*VALUES[i] for i in range(1,11))
        for i in range(1,11):self.inventory[i]=0
        self.progress()

    def town(self):
        self.donate()
        if self.inventory[15]:
            self.finished='won';self.cue('victory');self.message=f'You have saved the world. Score: {self.experience*2}. Play again? Y/N';return
        self.hp=self.max_hp;self.enter(self.level,1,0)
        self.message='The town priest accepts your treasure and restores your life. Return with the Crown.'

    def enemy_response(self):
        # Real-time controls must not give a monster extra attacks for keyboard
        # repeat, searching, drinking or ending a sword animation.
        if self.frame>=self.enemy_due:self.enemy_turn()

    def line_clear(self,x,y):
        dx=x*256+128-self.px;dy=y*256+128-self.pz
        steps=max(abs(dx),abs(dy))//64+1
        return all(self.free((self.px+dx*i//steps)//256,(self.pz+dy*i//steps)//256) for i in range(1,steps+1))

    def enemy_bearing(self):
        if not self.enemy:return ''
        dx=self.enemy['x']+.5-self.px/256;dy=self.enemy['y']+.5-self.pz/256
        delta=(math.atan2(dy,dx)-self.angle*math.tau/64+math.pi) % math.tau-math.pi
        return 'behind you' if abs(delta)>math.pi*.65 else 'on your right' if delta>.65 else 'on your left' if delta<-.65 else 'ahead'

    def enemy_turn(self):
        self.turns+=1
        self.enemy_due=self.frame+90
        if self.finished:return
        enemy=self.enemy
        if not enemy:
            if self.rng.random()<.015+.005*self.level:
                self.spawn_enemy(self.rng.randrange(10));self.message='You hear something approaching.'
            return
        ex,ey=enemy['x'],enemy['y'];mx,my=self.px//256,self.pz//256
        spec=self.creature(enemy['kind'])
        if (ex-mx)**2+(ey-my)**2<4 and self.line_clear(ex,ey):
            self.enemy_animation=26
            inv=self.inventory
            threshold=50-5*spec['dice']+15*(inv[19]>0)+5*(inv[19]+inv[18]+inv[17]+inv[23])
            if self.rng.randint(1,100)>=threshold:
                damage=int(self.rng.random()*spec['damage']/2+self.rng.random()*spec['damage']/2+1)
                self.hp=max(0,self.hp-damage);self.message=f"{spec['name']} hits you for {damage}, {self.enemy_bearing()}."
                self.hit_flash=10
                if not self.hp:
                    self.donate();self.finished='dead';self.message=f'Your quest ends here. Score: {self.experience*(1+bool(self.inventory[15]))}. Play again? Y/N'
            else:self.message=f"{spec['name']} misses."
            return
        # A single monster follows a shortest walkable route within this room.
        queue=deque([(mx,my)]);prev={(mx,my):None};found=False
        while queue:
            x,y=queue.popleft()
            if (x,y)==(ex,ey):found=True;break
            for dx,dy in DIRECTIONS:
                q=(x+dx,y+dy)
                if q not in prev and self.free(*q):prev[q]=(x,y);queue.append(q)
        if found and prev[(ex,ey)] is not None:enemy['x'],enemy['y']=prev[(ex,ey)]

    def damage_enemy(self,damage):
        if not self.enemy:return
        enemy=self.enemy;spec=self.creature(enemy['kind']);enemy['hp']-=damage
        if enemy['hp']<=0:
            self.experience+=spec['dice']*30;self.progress();self.state['enemy']=None;self.state['monster']=-1;self.enemy_animation=0
            self.message=f"Killed {spec['name']}. +{spec['dice']*30} experience."
            self.cue('kill')
        else:self.message=f"Hit {spec['name']} for {damage}."

    def begin_attack(self,bow=False):
        if self.attack:return
        if bow and self.projectile:self.message='Wait for the arrow to land.';return
        if bow and not self.inventory[24]:self.message='No arrows left.';return
        if bow:self.inventory[24]-=1
        if not self.enemy:self.message='You ready the bow.' if bow else 'You swing your sword.'
        self.attack={'bow':bow,'age':0,'room':(self.level,self.room)};self.render_attack=bow
        if not bow:
            self.attack['style']=self.sword_sequence%3;self.sword_sequence+=1

    def attack_hit(self,bow):
        if bow:
            angle=self.angle*math.tau/64;dx=math.cos(angle);dy=math.sin(angle)
            self.projectile={'x':self.px,'y':self.pz,'dx':dx,'dy':dy,'distance':0}
            self.message='Arrow away.';return
        if not self.enemy:return
        enemy=self.enemy;spec=self.creature(enemy['kind'])
        vx=enemy['x']+.5-self.px/256;vz=enemy['y']+.5-self.pz/256
        angle=self.angle*math.tau/64;forward=vx*math.cos(angle)+vz*math.sin(angle)
        across=abs(-vx*math.sin(angle)+vz*math.cos(angle))
        if vx*vx+vz*vz>=4:self.message='Too far away.'
        elif not self.line_clear(enemy['x'],enemy['y']):self.message='Stone blocks your attack.'
        elif forward<=0 or across>forward*.85:self.message='Face the monster to strike it.'
        elif int(self.rng.random()*100+5*(self.inventory[16]-1))>=101-5*spec['armor']-5*self.character_level:
            if self.attack:self.attack['contact']=True
            self.damage_enemy(int(self.rng.random()*4+self.rng.random()*4+1))
        else:self.message='Your sword missed.'

    def advance_arrow(self):
        arrow=self.projectile
        if not arrow:return
        # Small collision steps prevent tunnelling through a wall or creature.
        for _ in range(8):
            arrow['x']+=arrow['dx']*16;arrow['y']+=arrow['dy']*16;arrow['distance']+=16
            if not self.free(int(arrow['x'])//256,int(arrow['y'])//256) or arrow['distance']>=30*256:
                self.projectile=None;self.message='The arrow struck stone.';return
            enemy=self.enemy
            if enemy and abs(arrow['x']-(enemy['x']*256+128))<120 and abs(arrow['y']-(enemy['y']*256+128))<120:
                self.projectile=None;self.damage_enemy(self.rng.randint(1,4));return

    def door_ahead(self):
        x,y=self.px//256,self.pz//256;side=self.direction;dx,dy=DIRECTIONS[side]
        if self.room==40:
            lock=((13,11),(11,13),(8,13))[self.level-1]
            if (x+dx,y+dy)==lock and self.level not in self.opened:return 'locked'
        nb,eb,sb,wb=self.record['bounds']
        distance=(y-nb,eb-x,sb-y,x-wb)[side]
        bx,by=((x,nb),(eb,y),(x,sb),(wb,y))[side]
        if 0<=distance<=1 and self.free(bx,by):return 'exit_open' if (self.level,self.room,side) in self.passages else 'exit'
        return ''

    def open_room_door(self):
        ahead=self.door_ahead()
        if ahead=='locked':self.message='This stair door needs its matching key. Use U then K.';return
        if ahead=='exit_open':self.message='The passage is open. Walk forward.';return
        if ahead!='exit':self.message='Move close to an ordinary door and face it, then press Space.';return
        self.passages.add((self.level,self.room,self.direction))
        target=self.record['exits'][self.direction]
        self.message=(f'Stairs {"down" if target//100>self.level else "up"} to level {target//100}. Walk forward.' if target>100 else 'Door opened. Walk forward.')

    def grab(self):
        item,quantity=self.state['loot'];x,y=self.safe_point(*self.record['loot'])
        if not item:self.message='Nothing to take here.';return
        if (self.px/256-x-.5)**2+(self.pz/256-y-.5)**2>=4:self.message='Move closer to the treasure.';return
        if 16<=item<=19 and self.inventory[item]:
            self.swap_pending=(self.level,self.room,item,quantity)
            self.inspect(item,pickup=True,quantity=quantity);return
        self.inventory[item]+=quantity;self.state['loot']=[0,0]
        if item<=15:self.cue('treasure')
        self.inspect(item,pickup=True,quantity=quantity)

    def inspect(self,item,pickup=False,quantity=None):
        if type(item) is not int or not 1<=item<=25 or not self.inventory[item]:return False
        self.reveal={'item':item,'quantity':quantity if quantity is not None else self.inventory[item],
                     'age':0 if pickup else 100,'pickup':pickup}
        self.reveal_clock=0
        self.modal='treasure'
        self.reveal['named']=False
        self.message='Opening the treasure chest...' if pickup else self.treasure_label()
        if not pickup:self.reveal['named']=True
        return True

    def treasure_label(self):
        item=self.reveal['item'];quantity=self.reveal['quantity']
        quality=quantity if self.swap_pending else self.inventory[item]
        label=f'{ITEM_NAMES[item-1]} +{quality-1}' if 16<=item<=19 else f'{ITEM_NAMES[item-1]} - {quantity}.'
        if self.swap_pending:return label+' EXCHANGE? Y/N'
        return ('THE CROWN! Return it to the world.' if item==15 else label)+' G / SPACE: PUT AWAY'

    def search(self):
        self.notice_serial+=1;self.search_notice_ticks=45
        side=self.direction;a,b,c=self.record['secret'][3*side:3*side+3]
        if a and self.rng.random()*7>=4:
            self.secrets[(self.level,self.room)]=self.secrets.get((self.level,self.room),0)|(1<<side)
            self.passages.add((self.level,self.room,side))
            self.message='Found a secret passage.'
            self.search_notice=2;self.cue('discovery')
        else:
            self.message="Didn't find any. Face a wall and search again.";self.search_notice=1

    def use(self,key):
        inv=self.inventory
        if key=='k':
            if self.room!=40:self.message='Ordinary doors open with Space. Keys are for stair doors.';return
            x,y=((13,11),(11,13),(8,13))[self.level-1];dx,dy=DIRECTIONS[self.direction]
            if (self.px//256+dx,self.pz//256+dy)!=(x,y):self.message='Face the locked door from the adjacent square.';return
            if not inv[10+self.level]:self.message='No matching key.';return
            self.opened.add(self.level)
            self.message=(f'The key opens stairs DOWN to level {self.level+1}.' if self.level<3 else 'The key opens the vault door.')
        elif key=='j' and inv[20] and self.level==1 and self.room==16:
            x=29 if self.px//256==16 else 16;y=2 if self.pz//256>=5 else 15
            x,y=self.safe_point(x,y);self.px=x*256+128;self.pz=y*256+128;self.message='The jumping ring carries you across the lake.'
        elif key=='f' and inv[21] and self.enemy:
            inv[21]-=1;self.damage_enemy(self.rng.randint(10,29))
        elif key=='t' and inv[22]:
            if self.rng.random()<=.1:inv[22]-=1;self.message='The teleport gem broke.'
            else:
                target=self.record['exits'][self.direction]
                self.enter(self.level,target if 1<=target<=40 else self.room,self.direction)
                self.message='The gem carries you through the passage.'
        else:self.message='That item cannot be used here.'

    def command(self,key):
        key=key.lower()
        if self.finished:
            if key=='y':self.reset()
            elif key=='n':self.modal='ended'
            return
        if self.modal=='treasure':
            if self.swap_pending and key in ('y','n') and 75<=self.reveal['age']<130:
                lv,rm,item,quantity=self.swap_pending
                if key=='y':
                    self.states[(lv,rm)]['loot']=[item,self.inventory[item]];self.inventory[item]=quantity
                self.swap_pending=None
                if key=='y':self.message=self.treasure_label()
                else:self.reveal['age']=130;self.message='Left it there.'
                return
            if key in ('g',' ','~','i','\x1b'):
                self.reveal['age']=130
                self.swap_pending=None
                self.message='Putting treasure away.'
            return
        if self.swap_pending:
            if key in 'yn':
                lv,rm,item,quantity=self.swap_pending
                if key=='y':
                    self.states[(lv,rm)]['loot']=[item,self.inventory[item]];self.inventory[item]=quantity
                    self.inspect(item,pickup=True,quantity=quantity)
                else:self.message='Left it there.'
                self.swap_pending=None
            return
        if self.modal:
            if self.modal=='inventory':
                owned=[i for i in range(1,26) if self.inventory[i]]
                if key in ('[',']'):
                    self.inventory_cursor=(self.inventory_cursor+(1 if key==']' else -1))%max(1,len(owned));return
                if key=='g' and owned:self.inspect(owned[self.inventory_cursor%len(owned)]);return
            if key not in ('w',) or self.modal!='wait':self.modal=''
            return
        if self.use_pending:
            if key=='u':return
            self.use_pending=False;self.use(key);self.enemy_response();return
        if key in 'qzop':
            side={'q':0,'p':1,'z':2,'o':3}[key];self.direction=side;self.angle=ANGLES[side]
            dx,dy=DIRECTIONS[side];self.move(dx*256,dy*256,True)
        elif key=='a':self.begin_attack(False)
        elif key=='f':self.begin_attack(True)
        elif key=='s':self.search();self.enemy_response()
        elif key=='g':
            self.grab()
            if not self.modal:self.enemy_response()
        elif key=='d':
            if not self.inventory[25]:self.message='No potions left.'
            else:self.inventory[25]-=1;self.hp=min(self.max_hp,self.hp+self.rng.randint(1,8));self.message='Feels good.'
            self.enemy_response()
        elif key=='u':self.use_pending=True;self.message='Use what? K key / J jumping ring / F flame scroll / T teleport gem'
        elif key==' ':self.open_room_door()
        elif key=='i':self.modal='inventory'
        elif key=='h':self.modal='help'
        elif key=='w':self.modal='wait';self.message='Waiting. Press any key except W to continue.'

    def tick(self,keys=0,commands='',look=0,pitch=0,stick_turn=0,stick_walk=0):
        self.hit_flash=max(0,self.hit_flash-1);self.search_notice_ticks=max(0,self.search_notice_ticks-1)
        self.render_attack=None
        for key in commands[:16]:self.command(key)
        if self.modal=='treasure' and self.reveal:
            self.reveal_clock+=1
            age=self.reveal['age']
            if age<100 or age>=130:
                # Let the Crown's lifted close-up linger before its hold state.
                if self.reveal['item']!=15 or age<75 or age>=130 or self.reveal_clock%2==0:
                    self.reveal['age']+=1
            if 75<=self.reveal['age']<130 and not self.reveal.get('named'):
                self.message=self.treasure_label();self.reveal['named']=True
            if self.reveal['age']>=145:
                self.reveal=None;self.modal='';self.message='Treasure put away.'
                self.enemy_due=max(self.enemy_due,self.frame+30)
            return 128
        # Navigation also resumes play, just like a Crown movement command.
        # In particular, arrow controls must not get trapped in Wait/Help/Use.
        if (keys&15 or look or pitch or stick_turn or stick_walk) and not self.finished and not self.swap_pending:
            self.modal='';self.use_pending=False
        if self.finished or self.modal or self.use_pending or self.swap_pending:return 128
        self.frame+=1
        self.enemy_animation=max(0,self.enemy_animation-1)
        turn=2*(bool(keys&2)-bool(keys&1))+float(look)+max(-1,min(1,stick_turn))*.35
        if turn:self.angle=(self.angle+turn)%64;self.direction=int(((self.angle+8)//16+1)%4)
        self.pitch=max(-24,min(24,self.pitch+int(pitch)))
        forward=max(-36,min(36,36*(bool(keys&4)-bool(keys&8))+20*max(-1,min(1,stick_walk))))
        if forward:
            angle=self.angle*math.tau/64;self.move(round(math.cos(angle)*forward),round(math.sin(angle)*forward))
        if self.attack:
            self.attack['age']+=1;age=self.attack['age'];bow=self.attack['bow']
            if age==(19 if bow else 10):self.attack_hit(bow)
            if age>=(30 if bow else 35+2*bool(self.attack.get('contact'))):self.attack=None
        if self.frame>=self.enemy_due:self.enemy_turn()
        self.advance_arrow()
        if self.render_attack is not None:return 128|16|(512 if self.render_attack else 64)
        return 128

    def snapshot(self):
        if self.attack or self.projectile:raise ValueError('Finish the attack before saving.')
        names=('seed','frame','turns','hp','max_hp','experience','character_level','level','room','direction','angle','px','pz','inventory','finished')
        saved={name:getattr(self,name) for name in names}
        saved.update(version=1,angle=int(self.angle),view_angle=self.angle,pitch=self.pitch,enemy_due=self.enemy_due,rng=self.rng.getstate(),opened=sorted(self.opened),passages=[list(key) for key in self.passages],
            secrets=[[lv,rm,mask] for (lv,rm),mask in self.secrets.items()],
            visited=[list(key) for key in self.visited],states=[[lv,rm,value] for (lv,rm),value in self.states.items()])
        return saved

    def restore(self,saved):
        if not isinstance(saved,dict) or saved.get('version')!=1:raise ValueError('Unknown saved-game version.')
        fresh=CrownGame(saved['seed'])
        for name in ('frame','turns','hp','max_hp','experience','character_level','level','room','direction','angle','px','pz'):
            value=saved[name]
            if type(value) is not int or not 0<=value<=2**31-1:raise ValueError('Invalid saved player state.')
            setattr(fresh,name,value)
        if (fresh.level,fresh.room) not in fresh.rooms or fresh.direction>3 or fresh.angle>63 or fresh.hp>fresh.max_hp:
            raise ValueError('Invalid saved position or life points.')
        inv=saved['inventory']
        if len(inv)!=26 or any(type(v) is not int or not 0<=v<=1000000 for v in inv):raise ValueError('Invalid inventory.')
        fresh.inventory=inv[:]
        fine=saved.get('view_angle',fresh.angle)
        if type(fine) not in (int,float) or not math.isfinite(fine) or not 0<=fine<64:raise ValueError('Invalid saved view angle.')
        fresh.angle=fine
        fresh.pitch=saved.get('pitch',0)
        if type(fresh.pitch) is not int or not -24<=fresh.pitch<=24:raise ValueError('Invalid saved view tilt.')
        states={(lv,rm):value for lv,rm,value in saved['states']}
        if set(states)!=set(fresh.rooms):raise ValueError('Incomplete saved dungeon.')
        for value in states.values():
            item,count=value['loot']
            if type(item) is not int or not 0<=item<=25 or type(count) is not int or not 0<=count<=1000000:raise ValueError('Invalid room treasure.')
            if not -1<=value['monster']<=9:raise ValueError('Invalid creature kind.')
            enemy=value['enemy']
            if enemy and not(0<=enemy['kind']<10 and 0<=enemy['x']<32 and 0<=enemy['y']<22 and 0<enemy['hp']<1000):raise ValueError('Invalid saved creature.')
        fresh.states=states;fresh.opened=set(saved['opened'])
        fresh.passages={tuple(key) for key in saved.get('passages',[])}
        if any(len(key)!=3 or key[:2] not in fresh.rooms or key[2] not in range(4) for key in fresh.passages):raise ValueError('Invalid ordinary doors.')
        if not fresh.opened<={1,2,3}:raise ValueError('Invalid saved doors.')
        fresh.secrets={(lv,rm):mask for lv,rm,mask in saved['secrets']}
        if any(key not in fresh.rooms or not 0<=mask<16 for key,mask in fresh.secrets.items()):raise ValueError('Invalid saved passages.')
        fresh.visited={tuple(key) for key in saved['visited']}
        if not fresh.visited<=set(fresh.rooms):raise ValueError('Invalid saved exploration.')
        if not fresh.free(fresh.px//256,fresh.pz//256):raise ValueError('Saved position is inside a wall.')
        fresh.finished=saved['finished']
        due=saved.get('enemy_due',fresh.frame+90)
        if type(due) is not int or not fresh.frame<=due<=fresh.frame+90:raise ValueError('Invalid enemy timer.')
        fresh.enemy_due=due
        if fresh.finished not in ('','dead','won'):raise ValueError('Invalid saved outcome.')
        def tuples(v):return tuple(tuples(i) for i in v) if isinstance(v,list) else v
        fresh.rng.setstate(tuples(saved['rng']));fresh.epoch=self.epoch+1
        fresh.sound_events=[];fresh.sound_seq=0
        fresh.message=('Your quest has ended. Press Y for a new game, or Resume saved.' if fresh.finished=='dead' else
                       'You have saved the world. Press Y to play again.' if fresh.finished=='won' else 'Saved game restored.')
        self.__dict__.update(fresh.__dict__)

    def ui(self):
        enemy=self.enemy
        return dict(level=self.level,room=self.room,name=self.record['name'],hp=self.hp,max_hp=self.max_hp,
            gloves=('Leather gloves','Light plated leather gloves','Fine articulated gauntlets')[self.glove_tier()],
            experience=self.experience,rank=self.character_level,arrows=self.inventory[24],potions=self.inventory[25],
            facing=('North','East','South','West')[self.direction],message=self.message,modal=self.modal,
            audio=dict(epoch=self.epoch,sequence=self.sound_seq,events=self.sound_events),
            notice=(dict(id=self.notice_serial,text="DIDN'T FIND ANY" if self.search_notice==1 else 'PASSAGE FOUND',kind='miss' if self.search_notice==1 else 'found') if self.search_notice_ticks else None),
            door=('Locked stair door: U then K uses the matching key.' if self.door_ahead()=='locked' else 'Door ahead: Space opens it, then walk forward.' if self.door_ahead()=='exit' else 'Open passage: walk forward to continue.' if self.door_ahead()=='exit_open' else ''),
            finished=self.finished,seed=self.seed,visited=len(self.visited),has_crown=bool(self.inventory[15]),
            enemy=(dict(name=self.creature(enemy['kind'])['name'],hp=enemy['hp'],bearing=self.enemy_bearing()) if enemy else None),
            loot=(dict(name='Unopened treasure chest',quantity=None) if self.state['loot'][0] else None),
            prompt='use' if self.use_pending else 'swap' if self.swap_pending else 'replay' if self.finished and self.modal!='ended' else '',
            treasure=self.reveal,
            inventory_cursor=self.inventory_cursor,
            inventory=[dict(id=i+1,name=name,quantity=self.inventory[i+1],description=(f'{name} +{self.inventory[i+1]-1}' if 16<=i+1<=19 else f'{self.inventory[i+1]} {name}')) for i,name in enumerate(ITEM_NAMES) if self.inventory[i+1]],
            help=HELP)
