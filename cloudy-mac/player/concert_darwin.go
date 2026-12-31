package player

import (
	"context"
	"sync/atomic"
	"time"

	"github.com/nya-owo/cloudy/internal/beat"
)

type concertJob struct {
	cancel   context.CancelFunc
	progress atomic.Int32
	result   atomic.Pointer[beat.ConcertScore]
}

func (p *Player) stopConcert() {
	if p.concert != nil {
		p.concert.cancel()
		p.concert = nil
	}
}

// Use a second cursor on the existing download, never move the playback decoder.
func (p *Player) prepareConcert() {
	p.stopConcert()
	if p.stream == nil || p.track == nil || p.track.IsEpisode() {
		return
	}
	dl, _ := p.stream.source()
	length := p.Duration()
	if dl == nil || length < 2*time.Second || length > 30*time.Minute {
		return
	}
	ctx, cancel := context.WithCancel(context.Background())
	job := &concertJob{cancel: cancel}
	p.concert = job
	go func() {
		defer cancel()
		timer := time.NewTimer(450 * time.Millisecond)
		defer timer.Stop()
		select {
		case <-ctx.Done():
			return
		case <-timer.C:
		}
		dec, err := openSharedContext(ctx, dl, length.Milliseconds())
		if err != nil {
			job.progress.Store(-1)
			return
		}
		defer dec.Close()
		result := beat.ScanConcert(ctx, dec, length, func(i int) { job.progress.Store(int32(i)) })
		if result == nil {
			job.progress.Store(-1)
			return
		}
		job.result.Store(result)
		job.progress.Store(100)
	}()
}

func (p *Player) ConcertScore() (*beat.ConcertScore, int) {
	if p.concert == nil {
		return nil, -1
	}
	return p.concert.result.Load(), int(p.concert.progress.Load())
}
