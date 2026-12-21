A := ../../sdk/audio
CFLAGS := -std=c11 -O2 -Wall -Wextra -Istubs -I$(A)
.PHONY: test audio
test: audio
audio: build/audio build/big/stream.json build/small/stream.json
	./build/audio $(abspath build/big) $(abspath build/small)
build:
	mkdir -p $@
build/loop.wav: | build
	ffmpeg -v error -y -f lavfi -i "sine=frequency=437:sample_rate=22050:duration=150" $@
build/%/stream.json: build/loop.wav ../../tools/hb_audio_pack.py
	python3 ../../tools/hb_audio_pack.py --audio $< --out-dir build/$*/audio --frames-per-segment $(if $(filter big,$*),1280,96) --metadata-out $@
build/audio: test_audio_host.c host_hooks.h ../../system/audiod/audiod.c ../../sdk/hb_background.h ../../sdk/hb_jack.h ../../sdk/hb_shared.h $(wildcard stubs/*.h $(A)/*.[ch]) ../../sdk/hb_audio.h | build
	$(CC) $(CFLAGS) -include host_hooks.h -c $(A)/hba_engine.c -o build/engine.o
	$(CC) $(CFLAGS) -include host_hooks.h -c $(A)/hba_output.c -o build/output.o
	$(CC) $(CFLAGS) -DHBA_REFILL_HOST -I../../sdk $< ../../system/audiod/audiod.c $(A)/hba_worker.c $(A)/minimp3_impl.c build/engine.o build/output.o -o $@

.PHONY: keys
test: keys
keys: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk -I../../system/silver_resident test_keys.c -o build/keys
	./build/keys

.PHONY: touch
test: touch
touch: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk test_touch.c ../../sdk/hb_touch2.c -o build/touch
	./build/touch

.PHONY: feedback
test: feedback
feedback: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -DHB_FEEDBACK_TEST -I../../sdk test_feedback.c ../../sdk/hb_feedback.c -o build/feedback
	./build/feedback

.PHONY: services
test: services
services: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk -I../../system/silver_resident test_services.c ../../system/positiond/positiond.c -o build/services
	./build/services

.PHONY: resume
test: resume
resume: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk test_resume.c -o build/resume
	./build/resume

.PHONY: speech
test: speech
speech: | build
	$(CC) -std=c11 -Wall -Wextra -Werror test_speech.c -o build/speech
	./build/speech

.PHONY: chapter
chapter: | build
	test -f "$(RA_SOURCE)/core/readalong.c"
	$(CC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -I../../sdk \
		-I../../apps/speech_demo -I"$(RA_SOURCE)/core" test_chapter_voice.c \
		"$(RA_SOURCE)/core/readalong.c" -o build/chapter
	./build/chapter ../../../ipod-readalong/fixture/dist/the-lantern-keeper/chapters/ch01.txt

.PHONY: power
test: power
power: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk -I../../system/silver_resident test_power.c -o build/power
	./build/power

.PHONY: speechd
test: speechd
speechd: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -I../../sdk test_speechd.c -o build/speechd
	./build/speechd

.PHONY: vocalizer-book
vocalizer-book: | build
	test -f "$(RA_SOURCE)/app/ra_manifest.c"
	$(CC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
		-I"$(RA_SOURCE)/app" -I"$(RA_SOURCE)/core" -I"$(RA_SOURCE)/ui" -I../../sdk \
		test_vocalizer_book.c "$(RA_SOURCE)/app/ra_manifest.c" "$(RA_SOURCE)/app/ra_chapter.c" \
		"$(RA_SOURCE)/core/readalong.c" "$(RA_SOURCE)/ui/ra_inline_map.c" -o build/vocalizer-book
	./build/vocalizer-book

.PHONY: home
test: home
home: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk -I../../system/silver_resident test_home.c -o build/home
	./build/home

.PHONY: landscape
test: landscape
landscape: | build
	$(CC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -I../../sdk test_landscape.c ../../sdk/hb_orientation.c -o build/landscape
	./build/landscape

.PHONY: surface-api
test: surface-api
surface-api:
	$(CC) -std=c11 -Wall -Wextra -Werror -I../../sdk -fsyntax-only test_surface_api.c
