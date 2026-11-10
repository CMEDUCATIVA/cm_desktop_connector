require 'json'
require Rails.root.join('plugins/ia_colaborativa/app/services/ia_colaborativa/sara_tools/provider_connection').to_s

ActiveRecord::Base.logger = nil
I18n.locale = :es
$count = 0

def check(value, label)
  raise "FAIL: #{label}" unless value
  $count += 1
  puts "PASS: #{label}"
end

def stub(object, method, implementation)
  original = object.method(method)
  object.define_singleton_method(method, &implementation)
  yield
ensure
  object.define_singleton_method(method, original)
end

Connection = IaColaborativa::SaraTools::ProviderConnection
ProviderRow = IaColaborativa::ProviderSetting
Response = MemoriaRag::Motor::Respuesta
CALL = { 'id' => 'call_skill', 'type' => 'function', 'function' => { 'name' => 'cargar_skill', 'arguments' => '{"id":"general"}' } }
TOOLS = [{ type: 'function', function: { name: 'cargar_skill', description: 'Load', parameters: { type: 'object', properties: {} } } }]

Project.transaction do
  suffix = SecureRandom.hex(5)
  root = Project.create!(name: 'IA regression root', identifier: "ia-root-#{suffix}")
  root.enabled_module_names = (root.enabled_module_names + ['ia_colaborativa_menu']).uniq
  root.save!
  child = Project.create!(name: 'IA regression child', identifier: "ia-child-#{suffix}", parent: root)
  grandchild = Project.create!(name: 'IA regression grandchild', identifier: "ia-grand-#{suffix}", parent: child)
  other = Project.create!(name: 'IA regression other', identifier: "ia-other-#{suffix}")
  row = ProviderRow.seleccionar!('openai', project_id: root.id)
  row.api_key_clara = 'test-key'; row.model = 'gpt-test'; row.save!
  other_row = ProviderRow.seleccionar!('groq', project_id: other.id)
  other_row.api_key_clara = 'different-test-key'; other_row.model = 'groq-test'; other_row.save!
  [root, child, grandchild].each { |p| check(Connection.new(project_id: p.id).verify!.config[:model] == 'gpt-test', "root selection for #{p.id}") }
  check(Connection.new(project_id: other.id).config[:provider] == 'groq', 'independent root')
  old = Connection.new(project_id: child.id)
  row.update!(model: 'gpt-new')
  check(Connection.new(project_id: child.id).config[:model] == 'gpt-new', 'fresh model next turn')
  check(old.config[:model] == 'gpt-test', 'stable model during turn')
  child.update!(parent: other)
  check(Connection.new(project_id: grandchild.id).config[:provider] == 'groq', 'reparent resolves current root')
  child.update!(parent: root)
  check(Connection.new(project_id: grandchild.id).config[:provider] == 'openai', 'return to previous tree')

  %w[openai anthropic gemini cohere yandex groq ollama vllm].each do |provider|
    selected = ProviderRow.seleccionar!(provider, project_id: root.id)
    selected.api_key_clara = %w[ollama vllm].include?(provider) ? nil : 'test-key'
    selected.model = provider == 'openai' ? 'gpt-5-test' : "#{provider}-test"
    selected.base_url = selected.proveedor.base_url; selected.save!
    conn = Connection.new(project_id: child.id).verify!
    sent = nil
    conn.define_singleton_method(:send_request) do |url, headers, body|
      sent = { url: url, headers: headers, body: body }
      data = provider == 'anthropic' ? { content: [{ type: 'text', text: 'Done' }, { type: 'tool_use', id: 'call_native', name: 'cargar_skill', input: { id: 'general' } }] } : { choices: [{ message: { role: 'assistant', content: 'Done', tool_calls: [CALL] } }] }
      data = { message: { role: 'assistant', content: [{ type: 'text', text: 'Done' }], tool_calls: [CALL] } } if provider == 'cohere'
      Struct.new(:code, :body).new('200', data.to_json)
    end
    messages = [{ role: 'system', content: 'Instructions' }, { role: 'user', content: 'Question' }, { role: 'assistant', content: nil, tool_calls: [CALL] }, { role: 'tool', tool_call_id: 'call_skill', content: '{"success":true}' }]
    result = conn.complete(messages: messages, tools: TOOLS, tool_choice: { type: 'function', function: { name: 'cargar_skill' } }, temperature: 0.7, max_tokens: 128)
    check(result['tool_calls'][0]['function']['name'] == 'cargar_skill', "#{provider} tools normalized")
    if provider == 'anthropic'
      check(sent[:url].end_with?('/messages') && sent[:headers]['x-api-key'] == 'test-key', 'anthropic native authentication')
      check(sent[:body][:messages].last[:content][0][:tool_use_id] == 'call_skill', 'anthropic tool result roundtrip')
      check(sent[:body][:tool_choice] == { type: 'tool', name: 'cargar_skill' }, 'anthropic forced skill')
    elsif provider == 'gemini'
      check(sent[:url].end_with?('/openai/chat/completions'), 'gemini compatibility endpoint')
    elsif provider == 'cohere'
      check(sent[:url].end_with?('/v2/chat') && sent[:body][:tool_choice] == 'REQUIRED', 'cohere native endpoint and required skill')
      check(sent[:body][:messages].last['content'][0][:type] == 'document', 'cohere tool result document')
    elsif provider == 'yandex'
      check(sent[:url].start_with?('https://ai.api.cloud.yandex.net/'), 'yandex current compatible endpoint')
    elsif provider == 'openai'
      check(sent[:body][:max_completion_tokens] == 128 && !sent[:body].key?(:temperature), 'openai reasoning parameters')
    elsif %w[ollama vllm].include?(provider)
      check(!sent[:headers].key?('Authorization'), "#{provider} without fabricated credentials")
    end
  end
  %w[openai anthropic].each do |provider|
    selected = ProviderRow.seleccionar!(provider, project_id: root.id)
    selected.api_key_clara = nil; selected.update!(modo: 'suscripcion', model: 'subscription-model')
    status_method = provider == 'openai' ? :codex_estado : :suscripcion_estado
    stub(MemoriaRag::Motor, status_method, ->(**args) { Response.new(ok: true, datos: { 'sesion' => true }) }) do
      conn = Connection.new(project_id: grandchild.id).verify!
      check(conn.config[:mode] == 'suscripcion', "#{provider} subscription without API key")
      capture = nil
      stub(MemoriaRag::Motor, :asistente_suscripcion, ->(**args) { capture = args; Response.new(ok: true, datos: { 'message' => { 'role' => 'assistant', 'content' => 'OK' } }) }) do
        conn.complete(messages: [{ role: 'user', content: 'ping' }], tools: [], tool_choice: 'auto', temperature: 0.7, max_tokens: 128)
      end
      check(capture[:nemo] == MemoriaRag::Motor.memoria_de(root) && capture[:model] == 'subscription-model', "#{provider} uses root session and selected model")
    end
    stub(MemoriaRag::Motor, status_method, ->(**args) { Response.new(ok: true, datos: { 'sesion' => false }) }) do
      begin
        Connection.new(project_id: root.id).verify!; raise 'Should reject missing session'
      rescue Connection::Error => e
        check(e.message.include?('Inicia sesión'), "#{provider} missing session diagnostic")
      end
    end
    selected.update!(modo: 'api')
    begin
      Connection.new(project_id: root.id).verify!; raise 'Should reject missing key'
    rescue Connection::Error => e
      check(e.message.include?('Completa la clave'), "#{provider} API mode requires own key")
    end
  end
  # Controller actions with real rows, no network and no persistent mutations.
  child.reload
  root.reload
  original_user = User.current
  User.current = User.where(admin: true).first
  controller = IaColaborativaMenu::IaColaborativaMenuController.new
  controller.instance_variable_set(:@project, child)
  controller.params = ActionController::Parameters.new(proveedor: 'openai', modelo: 'draft-model', base_url: 'https://example.test/v1')
  before_count = ProviderRow.count
  rendered = nil
  draft = nil
  stub(controller, :clave_a_probar, ->(*) { 'test-key' }) do
    stub(controller, :render, ->(**args) { rendered = args }) do
      stub(IaColaborativa::ProviderCheck, :call, ->(**args) { draft = args[:selection]; { ok: true, mensaje: 'verified' } }) do
        controller.probar_conexion
      end
    end
  end
  check(draft.model == 'draft-model' && draft.modo == 'api' && draft.project_id == root.id, 'API probe uses unsaved model and authorized root')
  check(ProviderRow.count == before_count && !draft.persisted?, 'API probe does not persist selection')
  controller.params = ActionController::Parameters.new(proveedor: 'openai', modelo: 'draft-subscription')
  stub(controller, :render, ->(**args) { rendered = args }) do
    stub(IaColaborativa::ProviderCheck, :call, ->(**args) { draft = args[:selection]; { ok: true, mensaje: 'verified' } }) do
      controller.suscripcion_probar
    end
  end
  check(draft.model == 'draft-subscription' && draft.modo == 'suscripcion', 'subscription probe uses unsaved selected model')
  controller.params = ActionController::Parameters.new(proveedor: 'openai', modelo: 'saved-new', modo: 'api', api_key: 'test-key')
  redirect = nil
  checked_root = nil
  stub(controller, :sincronizar_con_el_motor, ->(*) { { texto: '' } }) do
    stub(controller, :redirect_con, ->(*args) { redirect = args }) do
      stub(IaColaborativa::ProviderCheck, :call, ->(**args) { checked_root = args[:project_id]; { ok: false, mensaje: 'model-rejected' } }) do
        controller.guardar_proveedor
      end
    end
  end
  puts({checked_root: checked_root, expected_root: root.id, redirect: redirect}.to_json) if checked_root != root.id
  check(checked_root == root.id && ProviderRow.del_ambito(root.id).find_by(selected: true).model == 'saved-new', 'save checks newly selected root model')
  check(redirect[0] == :error && redirect[1].include?('model-rejected'), 'failed connection is reported after save')
  denied_user = User.new(admin: false)
  stub(denied_user, :allowed_in_project?, ->(*) { false }) do
    User.current = denied_user
    stub(controller, :redirect_con, ->(*args) { redirect = args }) { controller.guardar_proveedor }
    check(redirect[0] == :error && redirect[1].include?('Solo el Administrador'), 'save retains root permission guard')
  end
  User.current = original_user
  check(Connection.new(project_id: nil).config[:provider].nil?, 'no authorized project means no provider')
  check(IaColaborativa::BaseAgent.provider_config(project_id: other.id)[:provider] == 'groq', 'legacy API consumer remains operational')
  raise ActiveRecord::Rollback
end
puts "RESULT: #{$count} checks passed; transaction rolled back"
