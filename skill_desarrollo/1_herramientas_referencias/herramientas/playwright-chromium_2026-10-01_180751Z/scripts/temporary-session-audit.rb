require 'json'
Rails.logger.level = Logger::ERROR
ActiveRecord::Base.logger = nil
user = User.where(admin: true, status: 1).first!
sid = Rack::Session::SessionId.new(SecureRandom.hex(32))
session = Sessions::SqlBypass.new(session_id: sid.private_id, data: {user_id: user.id, updated_at: Time.current})
path='/tmp/costos-audit-session.json'
begin
  projects = Project.active.joins(:enabled_modules).where(enabled_modules: {name: "costos"}).distinct.order(:id).limit(30)
  context_path = "/tmp/costos-audit-context.json"
  File.open(context_path, File::WRONLY|File::CREAT|File::TRUNC, 0600) do |f|
    f.write(JSON.generate(projects.map { |p| {id: p.id, identifier: p.identifier, parent_id: p.parent_id} }))
  end
  session.save
  puts "Rails environment: #{Rails.env}; temporary session lookup: #{Sessions::SqlBypass.lookup_data(sid.public_id)&.dig(:user_id) == user.id}"
  File.open(path, File::WRONLY|File::CREAT|File::TRUNC, 0600) { |f| f.write(JSON.generate({name: OpenProject::Configuration['session_cookie_name'], value: sid.public_id})) }
  ok = system('node', ARGV.fetch(0) { Rails.root.join('skill_desarrollo/1_herramientas_referencias/herramientas/playwright-chromium_2026-10-01_180751Z/auditorias/toolbar-estimaciones_2026-10-03/interaction.cjs').to_s })
  raise 'Browser audit failed' unless ok
ensure
  session.destroy
  File.delete(path) if File.exist?(path)
  File.delete(context_path) if context_path && File.exist?(context_path)
  puts 'Temporary audit session removed'
end
