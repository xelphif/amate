;;; SPDX-License-Identifier: AGPL-3.0-or-later
;;; Copyright (C) 2026 Joshua Quiroz
;;; Licensed under GNU Affero GPL v3 or later; see LICENSE.

;;; The defaults of amate, loaded at startup. Everything here may be redefined,
;;; either in the user's own file or while the program runs.

;;; Settings

(define scroll-step 60)   ; in pixels
(define zoom-step 10)     ; in percent
(define zoom-default 800) ; the width of a page, in pixels

;;; Commands: procedures without arguments, for keys to run

(define (scroll-down) (scroll 0 scroll-step))
(define (scroll-up) (scroll 0 (- scroll-step)))
(define (scroll-left) (scroll (- scroll-step) 0))
(define (scroll-right) (scroll scroll-step 0))
(define (scroll-down-half) (scroll 0 (quotient (window-height) 2)))
(define (scroll-up-half) (scroll 0 (- (quotient (window-height) 2))))

(define (zoom-in) (zoom-by zoom-step))
(define (zoom-out) (zoom-by (- zoom-step)))
(define (zoom-reset) (zoom zoom-default))

;;; Keys

(define *keymap* (make-hash-table))

;; The order that modifiers are written in makes no difference.
(define (normalize-chord mods key)
  (cons (sort mods (lambda (a b)
                     (string<? (symbol->string a) (symbol->string b))))
        key))

;; Make a key run a command. Give the name of the command, as in 'scroll-down, so
;; that redefining it also changes the key. A procedure works too.
(define (bind-key mods key command)
  (hash-set! *keymap* (normalize-chord mods key) command))

(define (unbind-key mods key)
  (hash-remove! *keymap* (normalize-chord mods key)))

;; C calls this for every key press. Returns whether the key was bound.
(define (dispatch-key mods key)
  (let ((command (hash-ref *keymap* (normalize-chord mods key))))
    (if command
        (begin
          ((if (symbol? command)
               (module-ref (current-module) command)
               command))
          #t)
        #f)))

(bind-key '() "j" 'scroll-down)
(bind-key '() "k" 'scroll-up)
(bind-key '() "h" 'scroll-left)
(bind-key '() "l" 'scroll-right)
(bind-key '() "d" 'scroll-down-half)
(bind-key '() "u" 'scroll-up-half)
(bind-key '() "G" 'goto-bottom)
(bind-key '() "g" 'goto-top)
(bind-key '() "+" 'zoom-in)
(bind-key '() "-" 'zoom-out)
(bind-key '() "=" 'zoom-reset)

;;; The user's own file, which comes last so that it can change anything above

(define (config-file name)
  (let ((dir (getenv "XDG_CONFIG_HOME")))
    (string-append (if (and dir (string-prefix? "/" dir))
                       dir
                       (string-append (getenv "HOME") "/.config"))
                   "/amate/" name)))

(let ((init (config-file "init.scm")))
  (if (file-exists? init)
      (primitive-load init)))
