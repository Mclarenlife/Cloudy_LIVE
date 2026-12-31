// Optional, read-only loopback adapter for github.com/nya-owo/cloudy.
package app

import (
	"bytes"
	"encoding/json"
	"net/http"
	"os"
	"time"

	"github.com/egoist/mygo"
)

type concertMember struct {
	ID   string `json:"id"`
	Name string `json:"name"`
}

func (a *app) startCloudyLive() {
	if os.Getenv("CLOUDY_LIVE") != "1" {
		return
	}
	go func() {
		client := &http.Client{
			Timeout:       700 * time.Millisecond,
			Transport:     &http.Transport{},
			CheckRedirect: func(*http.Request, []*http.Request) error { return http.ErrUseLastResponse },
		}
		ticker := time.NewTicker(50 * time.Millisecond)
		defer ticker.Stop()
		for range ticker.C {
			// All player and room access stays on Cloudy's main thread.
			var data []byte
			mygo.RunOnMain(func() {
				tr := a.pl.Current()
				if tr == nil {
					return
				}
				levels, _ := a.pl.Levels()
				bpm, _, _ := a.pl.AnalysisBPM()
				members := []concertMember{}
				if a.inTogether() {
					for _, m := range a.together.room.Members {
						members = append(members, concertMember{ID: m.ID, Name: m.Name})
					}
				}
				data, _ = json.Marshal(map[string]any{
					"title": tr.Name, "id": tr.ID, "playing": a.pl.Playing(),
					"time": a.pl.Position().Seconds(), "duration": a.pl.Duration().Seconds(),
					"bands": levels, "bpm": bpm, "members": members,
				})
			})
			if data == nil {
				continue
			}
			resp, err := client.Post("http://127.0.0.1:4177/cloudy", "application/json", bytes.NewReader(data))
			if err != nil {
				time.Sleep(time.Second)
				continue
			}
			resp.Body.Close()
		}
	}()
}
